import { copyFileSync, mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { terminalBinary } from "./lanes.ts";

export interface CliCase
{
    name: string;
    folder: string;
    commands: string[][];
    expectedCode: number;
    expectedError?: string;
    output?: string;
    prepare?: (folder: string) => void;
    requiredFile?: string;
    isVersionMasked?: boolean;
    isTerminal?: boolean;
    isGuide?: boolean;
}

export const successExitCode = 0;
const failureExitCode = 1;
const rootMask = "<root>";
const commitMask = "(<commit>)";
const commitPattern = /\([0-9a-f]{7,40}\)/g;
const cubicFont = "/System/Library/Fonts/Supplemental/STIXGeneral.otf";
const outputFile = "out.ttf";
const newFolder = "new";
const newFamilyCommand = "--init=New Family";
const newFamilyOutput = "new-family.md";
const displayFolder = "display";
const displayManifest = "display.md";
const displayInitCommand = "--init=Display";
const displaySheet = "sheets/GlyphSheet-Bold.svg";
const displaySansMonoFolder = "display-sans-mono";
const displaySansMonoManifest = "display-sans-mono.md";
const shapesFolder = "shapes";
const shapesManifest = "shapes.md";
const shapesSheet = "sheets/GlyphSheet-Regular.svg";
const shapesInitCommand = "--init=Shapes";
const shapesCircle = `<circle cx="480.5" cy="173" r="40.125" />`;
const shapesGroupRect = `<rect x="40" y="70" width="120" height="243" style="fill:none;stroke:#323232;stroke-width:0.5" />`;
const shapesCodepointC = "| `C`        |";
const shapesAdvanceRow = "| advance    | #444444 |\n";
const shapesAscenderRow = "| ascender           | int   |";
const displayGlyphRowA = "| `A`        |\r\n";
const cubicSheetFont = "/System/Library/Fonts/Supplemental/NotoSansSunuwar-Regular.otf";
const cubicSheetFontCopy = "cubic.otf";
const emptyCodepoints = [0xa0];
const families = [displayFolder, displaySansMonoFolder];
const weights = [
    { lower: "book", title: "Book" },
    { lower: "medium", title: "Medium" },
    { lower: "bold", title: "Bold" },
];

export function maskText(text: string, root: string, isVersionMasked: boolean): string
{
    const rooted = text.replaceAll(root, rootMask);

    return isVersionMasked ? rooted.replace(commitPattern, commitMask) : rooted;
}

function replaceText(file: string, findText: string, newText: string): void
{
    const text = readFileSync(file, "utf8");

    if (!text.includes(findText))
        throw new Error(`${file} does not hold ${findText}`);

    writeFileSync(file, text.replace(findText, () => newText));
}

function removeSection(file: string, heading: string): void
{
    const text = readFileSync(file, "utf8");
    const start = text.indexOf(`## ${heading}`);

    if (start < 0)
        throw new Error(`${file} does not hold ## ${heading}`);

    const next = text.indexOf("## ", start + 1);
    writeFileSync(file, text.slice(0, start) + (next < 0 ? "" : text.slice(next)));
}

function getTableOffset(data: Buffer, tag: string): number
{
    const sfntTableCountOffset = 4;
    const sfntTableRecordsOffset = 12;
    const sfntTableRecordLength = 16;
    const sfntTableTagLength = 4;
    const sfntTableOffsetField = 8;

    for (let table = 0; table < data.readUInt16BE(sfntTableCountOffset); ++table)
    {
        const record = sfntTableRecordsOffset + table * sfntTableRecordLength;

        if (data.toString("latin1", record, record + sfntTableTagLength) === tag)
            return data.readUInt32BE(record + sfntTableOffsetField);
    }

    throw new Error(`sfnt has no ${tag} table`);
}

function unmapSegment(file: string, data: Buffer, subtable: number, codepoint: number): boolean
{
    const format4HeaderLength = 14;
    const format4SegmentCountOffset = 6;
    const wordLength = 2;
    const deltaMask = 0xffff;
    const codepointSpan = 0x10000;
    const segmentCount = data.readUInt16BE(subtable + format4SegmentCountOffset) / 2;
    const endBase = subtable + format4HeaderLength;
    const startBase = endBase + segmentCount * wordLength + wordLength;
    const deltaBase = startBase + segmentCount * wordLength;
    const rangeOffsetBase = deltaBase + segmentCount * wordLength;

    for (let segment = 0; segment < segmentCount; ++segment)
    {
        const endCode = data.readUInt16BE(endBase + segment * wordLength);
        const startCode = data.readUInt16BE(startBase + segment * wordLength);
        const rangeOffset = data.readUInt16BE(rangeOffsetBase + segment * wordLength);

        if (startCode <= codepoint && codepoint <= endCode)
        {
            if (startCode === endCode && rangeOffset === 0)
            {
                data.writeUInt16BE((codepointSpan - codepoint) & deltaMask, deltaBase + segment * wordLength);
                return true;
            }

            throw new Error(`${file} cannot unmap U+${codepoint.toString(16)}`);
        }
    }

    return false;
}

function unmapGroup(file: string, data: Buffer, subtable: number, codepoint: number): boolean
{
    const format12HeaderLength = 16;
    const format12GroupLength = 12;
    const format12GroupCountOffset = 12;
    const groupEndOffset = 4;
    const groupGlyphOffset = 8;
    const glyphIdNone = 0;

    for (let group = 0; group < data.readUInt32BE(subtable + format12GroupCountOffset); ++group)
    {
        const base = subtable + format12HeaderLength + group * format12GroupLength;
        const startCharCode = data.readUInt32BE(base);
        const endCharCode = data.readUInt32BE(base + groupEndOffset);

        if (startCharCode <= codepoint && codepoint <= endCharCode)
        {
            if (startCharCode === endCharCode)
            {
                data.writeUInt32BE(glyphIdNone, base + groupGlyphOffset);
                return true;
            }

            throw new Error(`${file} cannot unmap U+${codepoint.toString(16)}`);
        }
    }

    return false;
}

function unmapCodepoint(file: string, codepoint: number): void
{
    const data = readFileSync(file);
    const cmapOffset = getTableOffset(data, "cmap");
    const cmapSubtableCountOffset = 2;
    const cmapEncodingRecordsOffset = 4;
    const cmapEncodingRecordLength = 8;
    const cmapSubtableOffsetField = 4;
    const format4 = 4;
    const format12 = 12;
    const visited = new Set<number>();
    let isUnmapped = false;

    for (let index = 0; index < data.readUInt16BE(cmapOffset + cmapSubtableCountOffset); ++index)
    {
        const record = cmapOffset + cmapEncodingRecordsOffset + index * cmapEncodingRecordLength;
        const subtable = cmapOffset + data.readUInt32BE(record + cmapSubtableOffsetField);
        const format = data.readUInt16BE(subtable);

        if (!visited.has(subtable))
        {
            visited.add(subtable);

            if (format === format4)
                isUnmapped = unmapSegment(file, data, subtable, codepoint) || isUnmapped;
            else if (format === format12)
                isUnmapped = unmapGroup(file, data, subtable, codepoint) || isUnmapped;
            else
                throw new Error(`${file} cannot unmap U+${codepoint.toString(16)} in cmap format ${format}`);
        }
    }

    if (!isUnmapped)
        throw new Error(`${file} does not map U+${codepoint.toString(16)}`);

    writeFileSync(file, data);
}

function createFolder(folder: string): void
{
    mkdirSync(folder);
}

function createShapesInitFailure(name: string, expectedError: string, prepare: (folder: string) => void): CliCase
{
    return {
        name,
        folder: shapesFolder,
        commands: [[shapesInitCommand]],
        expectedCode: failureExitCode,
        expectedError,
        prepare,
    };
}

function createArgumentCase(name: string, args: string[], isVersionMasked: boolean): CliCase
{
    return {
        name,
        folder: newFolder,
        commands: [args],
        expectedCode: successExitCode,
        prepare: createFolder,
        isVersionMasked,
    };
}

function createGuideCase(name: string, args: string[]): CliCase
{
    return { ...createArgumentCase(name, args, false), isGuide: true };
}

const initCases: CliCase[] = [
    {
        name: "init new family",
        folder: newFolder,
        commands: [[newFamilyCommand]],
        expectedCode: successExitCode,
        output: newFamilyOutput,
        prepare: createFolder,
    },
    {
        name: "init twice",
        folder: newFolder,
        commands: [[newFamilyCommand], [newFamilyCommand]],
        expectedCode: successExitCode,
        output: newFamilyOutput,
        prepare: createFolder,
    },
    {
        name: "init manifest path is a folder",
        folder: newFolder,
        commands: [[newFamilyCommand]],
        expectedCode: failureExitCode,
        expectedError: "failed to write manifest file",
        prepare: (folder) =>
        {
            createFolder(folder);
            mkdirSync(join(folder, newFamilyOutput));
        },
    },
    {
        name: "init moved artwork",
        folder: shapesFolder,
        commands: [[shapesInitCommand]],
        expectedCode: successExitCode,
    },
    {
        name: "init moved artwork with a child",
        folder: shapesFolder,
        commands: [[shapesInitCommand]],
        expectedCode: successExitCode,
        prepare: (folder) => replaceText(join(folder, shapesSheet), shapesCircle, `<circle cx="480.5" cy="173" r="40.125"><title>Dot</title></circle>`),
    },
    {
        name: "init unchanged family",
        folder: displayFolder,
        commands: [[displayInitCommand]],
        expectedCode: successExitCode,
    },
    {
        name: "init removed glyph row",
        folder: displayFolder,
        commands: [[displayInitCommand]],
        expectedCode: successExitCode,
        prepare: (folder) => replaceText(join(folder, displayManifest), displayGlyphRowA, ""),
    },
    {
        name: "init glyphs table from sheet",
        folder: displaySansMonoFolder,
        commands: [["--init=Display Sans Mono"]],
        expectedCode: successExitCode,
        prepare: (folder) => removeSection(join(folder, displaySansMonoManifest), "glyphs"),
    },
    {
        name: "init default guides and colour",
        folder: displayFolder,
        commands: [[displayInitCommand]],
        expectedCode: successExitCode,
        prepare: (folder) =>
        {
            removeSection(join(folder, displayManifest), "guides");
            removeSection(join(folder, displayManifest), "colour");
        },
    },
    {
        name: "init unsupported element",
        folder: shapesFolder,
        commands: [[shapesInitCommand]],
        expectedCode: failureExitCode,
        expectedError: "artwork tag has no shift rule",
        prepare: (folder) => replaceText(join(folder, shapesSheet), shapesCircle, `<polygon points="440,100 520,100 480,240" />`),
    },
    createShapesInitFailure("init reserved codepoint", "reserved glyph row", (folder) =>
        replaceText(join(folder, shapesManifest), shapesCodepointC, "| ` `        |")),
    createShapesInitFailure("init long codepoint text", "unsupported glyph row", (folder) =>
        replaceText(join(folder, shapesManifest), shapesCodepointC, "| `ABCD`     |")),
    createShapesInitFailure("init sheet is not XML", "glyph sheet is not valid XML", (folder) =>
        writeFileSync(join(folder, shapesSheet), "not a sheet")),
    createShapesInitFailure("init group without rect", "glyph group has no rect cell", (folder) =>
        replaceText(join(folder, shapesSheet), shapesGroupRect, "")),
    createShapesInitFailure("init missing colour row", "manifest table cell missing", (folder) =>
        replaceText(join(folder, shapesManifest), shapesAdvanceRow, "")),
    createShapesInitFailure("init invalid type cell", "value not in {int, float, em, bool, string, colour, alias, numbers}", (folder) =>
        replaceText(join(folder, shapesManifest), shapesAscenderRow, "| ascender           | what  |")),
    createShapesInitFailure("init sheets folder is a file", "failed to create sheets directory", (folder) =>
    {
        rmSync(join(folder, "sheets"), { recursive: true });
        writeFileSync(join(folder, "sheets"), "");
    }),
    createShapesInitFailure("init sheet path is a folder", "failed to write glyph sheet", (folder) =>
    {
        rmSync(join(folder, shapesSheet));
        mkdirSync(join(folder, shapesSheet));
    }),
    {
        name: "init without value",
        folder: shapesFolder,
        commands: [["--init"]],
        expectedCode: successExitCode,
    },
];

const buildCases: CliCase[] = [
    ...families.flatMap((family) => weights.map((weight) => ({
        name: `build ${family} ${weight.lower}`,
        folder: family,
        commands: [[`--build=${family}.md`, `--weight=${weight.lower}`, `--out=${outputFile}`]],
        expectedCode: successExitCode,
        output: outputFile,
    }))),
    {
        name: "build shapes regular",
        folder: shapesFolder,
        commands: [[`--build=${shapesManifest}`, "--weight=regular", `--out=${outputFile}`]],
        expectedCode: successExitCode,
        output: outputFile,
    },
    {
        name: "build shapes with zero-size artwork",
        folder: shapesFolder,
        commands: [[`--build=${shapesManifest}`, "--weight=regular", `--out=${outputFile}`]],
        expectedCode: successExitCode,
        output: outputFile,
        prepare: (folder) => replaceText(join(folder, shapesSheet), shapesCircle, `${shapesCircle}<rect x="440" y="100" width="0" height="0" /><circle cx="440" cy="100" r="0" />`),
    },
    {
        name: "build without weight",
        folder: displayFolder,
        commands: [[`--build=${displayManifest}`, `--out=${outputFile}`]],
        expectedCode: failureExitCode,
        expectedError: "Expected the option --weight",
    },
    {
        name: "build without out",
        folder: displayFolder,
        commands: [[`--build=${displayManifest}`, "--weight=bold"]],
        expectedCode: failureExitCode,
        expectedError: "Expected the option --out",
    },
    {
        name: "build unknown weight",
        folder: displayFolder,
        commands: [[`--build=${displayManifest}`, "--weight=heavy", `--out=${outputFile}`]],
        expectedCode: failureExitCode,
        expectedError: "unknown weight",
    },
    {
        name: "build empty weight",
        folder: displayFolder,
        commands: [[`--build=${displayManifest}`, "--weight", `--out=${outputFile}`]],
        expectedCode: failureExitCode,
        expectedError: "unknown weight",
    },
    {
        name: "build out folder missing",
        folder: displayFolder,
        commands: [[`--build=${displayManifest}`, "--weight=bold", "--out=absent/out.ttf"]],
        expectedCode: failureExitCode,
        expectedError: "failed to write font file",
    },
    {
        name: "build missing sheet",
        folder: displayFolder,
        commands: [[`--build=${displayManifest}`, "--weight=bold", `--out=${outputFile}`]],
        expectedCode: failureExitCode,
        expectedError: "glyph sheet not found",
        prepare: (folder) => rmSync(join(folder, displaySheet)),
    },
    {
        name: "build missing manifest",
        folder: displayFolder,
        commands: [["--build=absent.md", "--weight=bold", `--out=${outputFile}`]],
        expectedCode: failureExitCode,
        expectedError: "Could not find file",
    },
];

const extractCases: CliCase[] = [
    ...weights.map((weight) => ({
        name: `extract ${displaySansMonoFolder} ${weight.lower}`,
        folder: displaySansMonoFolder,
        commands: [[`--extract=DisplaySansMono${weight.title}.ttf`, `--manifest=${displaySansMonoManifest}`, `--weight=${weight.lower}`]],
        expectedCode: successExitCode,
        output: `sheets/GlyphSheet-${weight.title}.svg`,
        prepare: (folder: string) => rmSync(join(folder, "sheets"), { recursive: true }),
    })),
    {
        name: "extract cubic outlines",
        folder: displayFolder,
        commands: [[`--extract=${cubicSheetFontCopy}`, `--manifest=${displayManifest}`, "--weight=book"]],
        expectedCode: successExitCode,
        output: "sheets/GlyphSheet-Book.svg",
        requiredFile: cubicSheetFont,
        prepare: (folder) =>
        {
            rmSync(join(folder, "sheets"), { recursive: true });
            copyFileSync(cubicSheetFont, join(folder, cubicSheetFontCopy));

            for (const codepoint of emptyCodepoints)
                unmapCodepoint(join(folder, cubicSheetFontCopy), codepoint);
        },
    },
    {
        name: "extract cubic font with an empty outline",
        folder: displayFolder,
        commands: [[`--extract=${cubicFont}`, `--manifest=${displayManifest}`, "--weight=book"]],
        expectedCode: failureExitCode,
        expectedError: "glyph has no outline",
        requiredFile: cubicFont,
    },
    {
        name: "extract without glyphs table",
        folder: displaySansMonoFolder,
        commands: [["--extract=DisplaySansMonoBold.ttf", `--manifest=${displaySansMonoManifest}`, "--weight=bold"]],
        expectedCode: successExitCode,
        output: displaySheet,
        prepare: (folder) =>
        {
            removeSection(join(folder, displaySansMonoManifest), "glyphs");
            rmSync(join(folder, "sheets"), { recursive: true });
        },
    },
    {
        name: "extract from a file that is not a font",
        folder: displayFolder,
        commands: [[`--extract=${displayManifest}`, `--manifest=${displayManifest}`, "--weight=bold"]],
        expectedCode: failureExitCode,
        expectedError: "font cannot be opened",
    },
    {
        name: "extract from an empty file",
        folder: displayFolder,
        commands: [["--extract=empty.ttf", `--manifest=${displayManifest}`, "--weight=bold"]],
        expectedCode: failureExitCode,
        expectedError: "font cannot be opened",
        prepare: (folder) => writeFileSync(join(folder, "empty.ttf"), ""),
    },
    {
        name: "extract without manifest",
        folder: displaySansMonoFolder,
        commands: [["--extract=DisplaySansMonoBold.ttf", "--weight=bold"]],
        expectedCode: failureExitCode,
        expectedError: "Expected the option --manifest",
    },
];

const argumentCases: CliCase[] = [
    createGuideCase("no argument", []),
    createGuideCase("help long option", ["--help"]),
    createGuideCase("help short option", ["-h"]),
    createGuideCase("unknown option", ["--unknown"]),
    createArgumentCase("version long option", ["--version"], true),
    createArgumentCase("version short option", ["-v"], true),
    {
        name: "help in a terminal",
        folder: newFolder,
        commands: [["--help"]],
        expectedCode: successExitCode,
        prepare: createFolder,
        isTerminal: true,
        isGuide: true,
        requiredFile: terminalBinary,
    },
];

export const cliCases: CliCase[] = [
    ...initCases,
    ...buildCases,
    ...extractCases,
    ...argumentCases,
];
