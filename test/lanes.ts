import { cpSync, mkdtempSync, readdirSync, readFileSync, realpathSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join, relative, resolve } from "node:path";

export interface ProcessResult
{
    code: number;
    stdout: string;
    stderr: string;
}

export type FileSnapshot = Map<string, Buffer>;

const testDir = import.meta.dir;
const projectDir = join(testDir, "..");
const fixtureDir = join(testDir, "fixture");
const defaultGgwpBinary = join(projectDir, "Builds", "Release", "ggwp");
const defaultReferenceBinary = join(projectDir, "..", "jam", "cli-backup", "ggwp");
const guideFile = join(projectDir, "Source", "HELP.md");
const guideTitle = "GGWP: GlyphSheet";
const escapePattern = /\x1b\[[0-9;?]*[A-Za-z]/g;
const drawingPattern = /[\u2500-\u257f\u2022\s]/g;
const markupPattern = /^(---|```|\|( --- \|)+)\r?$|^(#+|-) |\*\*|[`|\s]/gm;
const temporaryPrefix = "ggwp-suite-";
const ansiBannerPattern = /^(\^D\x08\x08)?\x1b\[[0-9;]*m[\s\S]*? v0\.0\.1\r?\n/;
const processTimeoutMs = 120000;

export const testTimeoutMs = 260000;
export const ggwpBinary = resolve(process.env.GGWP_BINARY ?? defaultGgwpBinary);
export const referenceBinary = resolve(process.env.GGWP_REFERENCE_BINARY ?? defaultReferenceBinary);
export const terminalBinary = "/usr/bin/script";
const stripDebugBannerEnabled = process.env.GGWP_STRIP_DEBUG_BANNER === "1";

function stripDebugBanner(text: string): string
{
    return stripDebugBannerEnabled ? text.replace(ansiBannerPattern, "$1") : text;
}

export async function applyToTempDirectory<Result>(apply: (root: string) => Promise<Result>): Promise<Result>
{
    const root = realpathSync(mkdtempSync(join(tmpdir(), temporaryPrefix)));

    try
    {
        cpSync(fixtureDir, root, { recursive: true });

        return await apply(root);
    }
    finally
    {
        rmSync(root, { recursive: true, force: true });
    }
}

export function getFileSnapshot(root: string): FileSnapshot
{
    const files = readdirSync(root, { recursive: true, withFileTypes: true })
        .filter((entry) => entry.isFile())
        .map((entry) => join(entry.parentPath, entry.name))
        .sort();

    return new Map(files.map((file) => [relative(root, file), readFileSync(file)]));
}

export async function runCli(args: string[], cwd: string, binary: string): Promise<ProcessResult>
{
    const proc = Bun.spawn([binary, ...args], {
        cwd,
        stdin: "ignore",
        stdout: "pipe",
        stderr: "pipe",
        timeout: processTimeoutMs,
    });

    const [stdoutBytes, stderrBytes, code] = await Promise.all([
        new Response(proc.stdout).arrayBuffer(),
        new Response(proc.stderr).arrayBuffer(),
        proc.exited,
    ]);
    const stdoutText = Buffer.from(stdoutBytes).toString("latin1");
    const stderrText = Buffer.from(stderrBytes).toString("latin1");

    if (proc.signalCode !== null)
        throw new Error(`${binary} ${args.join(" ")} ended by ${proc.signalCode}: ${stderrText}`);

    return { code, stdout: stripDebugBanner(stdoutText), stderr: stripDebugBanner(stderrText) };
}

function getGuideStart(output: string): number
{
    const start = output.indexOf(guideTitle);

    if (start < 0)
        throw new Error(`the output does not hold ${guideTitle}`);

    return start;
}

export function getGuideLead(output: string): string
{
    return output.slice(0, getGuideStart(output));
}

export function getGuideText(output: string): string
{
    const guide = Buffer.from(output.slice(getGuideStart(output)), "latin1").toString("utf8");

    return guide.replace(escapePattern, "").replace(drawingPattern, "");
}

export function getGuideSource(): string
{
    return readFileSync(guideFile, "utf8").replace(markupPattern, "");
}
