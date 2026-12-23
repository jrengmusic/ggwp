import { describe, expect, test } from "bun:test";
import { existsSync } from "node:fs";
import { join } from "node:path";
import { cliCases, maskText, type CliCase } from "./cases.ts";
import {
    applyToTempDirectory,
    getFileSnapshot,
    getGuideLead,
    getGuideSource,
    getGuideText,
    ggwpBinary,
    referenceBinary,
    runCli,
    terminalBinary,
    testTimeoutMs,
    type FileSnapshot,
    type ProcessResult,
} from "./lanes.ts";

interface CaseOutcome
{
    processes: ProcessResult[];
    files: FileSnapshot;
}

const contextLength = 40;

function getDifferences(candidate: FileSnapshot, reference: FileSnapshot): string[]
{
    const differences: string[] = [];

    for (const [name, referenceBytes] of reference)
    {
        const candidateBytes = candidate.get(name) ?? Buffer.alloc(0);

        if (!candidateBytes.equals(referenceBytes))
        {
            const length = Math.min(candidateBytes.length, referenceBytes.length);
            let offset = 0;

            while (offset < length && candidateBytes[offset] === referenceBytes[offset])
                offset += 1;

            const start = Math.max(0, offset - contextLength);
            const end = offset + contextLength;
            differences.push(
                `${name} at ${offset}: candidate ${JSON.stringify(candidateBytes.toString("utf8", start, end))}, reference ${JSON.stringify(referenceBytes.toString("utf8", start, end))}`,
            );
        }
    }

    return differences;
}

async function runCase(cliCase: CliCase, binary: string): Promise<CaseOutcome>
{
    return applyToTempDirectory(async (root) =>
    {
        const folder = join(root, cliCase.folder);
        const processes: ProcessResult[] = [];

        cliCase.prepare?.(folder);

        for (const args of cliCase.commands)
        {
            const result = cliCase.isTerminal === true
                ? await runCli(["-q", "/dev/null", binary, ...args], folder, terminalBinary)
                : await runCli(args, folder, binary);
            const isVersionMasked = cliCase.isVersionMasked === true;

            processes.push({
                code: result.code,
                stdout: maskText(result.stdout, root, isVersionMasked),
                stderr: maskText(result.stderr, root, isVersionMasked),
            });
        }

        return { processes, files: getFileSnapshot(folder) };
    });
}

describe("ggwp conformance", () =>
{
    for (const cliCase of cliCases)
    {
        const isSkipped = cliCase.requiredFile !== undefined && !existsSync(cliCase.requiredFile);

        test.skipIf(isSkipped)(cliCase.name, async () =>
        {
            const reference = await runCase(cliCase, referenceBinary);
            const candidate = await runCase(cliCase, ggwpBinary);

            expect(reference.processes.at(-1)?.code).toBe(cliCase.expectedCode);

            if (cliCase.expectedError !== undefined)
                expect(reference.processes.at(-1)?.stderr).toContain(cliCase.expectedError);

            if (cliCase.output !== undefined)
                expect(reference.files.has(cliCase.output)).toBe(true);

            if (cliCase.isGuide === true)
            {
                const [candidateProcess] = candidate.processes;
                const [referenceProcess] = reference.processes;

                expect(getGuideLead(candidateProcess.stdout)).toBe(getGuideLead(referenceProcess.stdout));
                expect(getGuideText(candidateProcess.stdout)).toBe(getGuideSource());
                expect(candidateProcess.stderr).toBe(referenceProcess.stderr);
                expect(candidateProcess.code).toBe(referenceProcess.code);
            }
            else
            {
                expect(candidate.processes).toEqual(reference.processes);
            }

            expect([...candidate.files.keys()]).toEqual([...reference.files.keys()]);
            expect(getDifferences(candidate.files, reference.files)).toEqual([]);
        }, testTimeoutMs);
    }

    test("a changed byte is a difference", () =>
    {
        const reference: FileSnapshot = new Map([["out.ttf", Buffer.from([0, 1, 2])]]);
        const candidate: FileSnapshot = new Map([["out.ttf", Buffer.from([0, 1, 3])]]);

        expect(getDifferences(reference, reference)).toEqual([]);
        expect(getDifferences(candidate, reference)).toHaveLength(1);
    });
});
