import { describe, expect, test } from "bun:test";
import { readFileSync, rmSync } from "node:fs";
import { join } from "node:path";
import {
    applyToTempDirectory,
    fixtureDir,
    getFileSnapshot,
    getFirstDifference,
    getNumPdfImages,
    getPdfDifferences,
    getPdfImageHeights,
    getPdfPageContents,
    getPdfPages,
    getPdfText,
    referenceBinary,
    removeAnsi,
    removeWhiteSpace,
    runCli,
    stampBinary,
    testTimeoutMs,
    type FileSnapshot,
    type PdfPage,
    type ProcessResult,
} from "./lanes.ts";
import {
    a4Size,
    boxDefaultsCase,
    byteOrderMarkPdfCase,
    changedWordCase,
    coverCase,
    crlfPdfCase,
    emptyValuesCase,
    escapedCase,
    failureCases,
    indexCase,
    indexClassCase,
    indexSectionCount,
    indexTerms,
    indexTitle,
    manyCase,
    manySectionCount,
    maskText,
    outputFile,
    paragraphsPerSection,
    pastryAnchor,
    pastryTerm,
    pdfCases,
    plainPdfCase,
    plotCase,
    referenceCases,
    sectionTerm,
    tallCase,
    tallDiagramCase,
    tallPairCase,
    type CliCase,
    type PdfFacts,
} from "./cases.ts";

interface CaseOutcome
{
    result: ProcessResult;
    files: FileSnapshot;
}

const pdfExtension = ".pdf";
const pdfSizeTolerance = 0.01;
const firstSection = 1;
const firstParagraph = 0;
const firstPageNumber = 1;
const lastPageIndex = -1;
const singlePageCount = 1;
const singleItem = 1;
const singleOccurrence = 1;
const headingCopyCount = 2;
const tallPairImageCount = 2;
const notFoundIndex = -1;
const pageNumberSeparator = ",";
const indexHeading = "Index";
const byteSampleName = "out.txt";
const strokeColourPattern = /([\d.]+) ([\d.]+) ([\d.]+) RG/g;
const fillColourPattern = /([\d.]+) ([\d.]+) ([\d.]+) rg/g;
const colourTolerance = 0.01;
const expectedStrokeColour = "#f21818";
const hexPrefixLength = 1;
const hexChannelLength = 2;
const hexRadix = 16;
const colourChannelCount = 3;
const colourChannelMax = 255;
const pageMarginPoints = 56.693;
const a4ContentHeight = a4Size.height - 2 * pageMarginPoints;
const minimumPageFill = 0.9;
const escapedIndexOrder = ["snake_case", "zebra", "Éclat", "état", "Ñu"];

function getMaskedResult(result: ProcessResult, root: string): ProcessResult
{
    return { code: result.code, stdout: maskText(result.stdout, root), stderr: maskText(result.stderr, root) };
}

async function runCase(cliCase: CliCase, binary: string): Promise<CaseOutcome>
{
    return applyToTempDirectory(async (root) =>
    {
        cliCase.prepare?.(root);

        const result = getMaskedResult(await runCli(cliCase.args, root, binary), root);

        return { result, files: getFileSnapshot(root) };
    });
}

async function runPdfCommand(root: string, cliCase: CliCase): Promise<Buffer>
{
    rmSync(join(root, outputFile), { force: true });

    const result = await runCli(cliCase.args, root, stampBinary);

    expect(result.code).toBe(cliCase.expectedCode);

    return readFileSync(join(root, outputFile));
}

function getParagraphAnchor(section: number, paragraph: number): string
{
    return removeWhiteSpace(`Section ${section} paragraph ${paragraph}.`);
}

function getDocumentText(pages: PdfPage[]): string
{
    return pages.map((page) => page.text).join("");
}

function getBodyPages(pages: PdfPage[]): PdfPage[]
{
    return pages.slice(0, lastPageIndex);
}

function getOccurrenceCount(text: string, anchor: string): number
{
    return text.split(anchor).length - singleOccurrence;
}

function getPageNumbersHolding(pages: PdfPage[], anchorText: string): number[]
{
    return pages.flatMap((page, index) => page.text.includes(anchorText) ? [index + firstPageNumber] : []);
}

function getSectionPageNumbers(bodyPages: PdfPage[]): number[]
{
    const pageNumbers: number[] = [];

    for (let section = firstSection; section <= indexSectionCount; ++section)
        pageNumbers.push(...getPageNumbersHolding(bodyPages, getParagraphAnchor(section, firstParagraph)));

    return pageNumbers;
}

function getIndexedPages(bodyPages: PdfPage[], term: string): number[]
{
    if (term === sectionTerm)
        return getSectionPageNumbers(bodyPages);

    if (term === pastryTerm)
        return getPageNumbersHolding(bodyPages, removeWhiteSpace(pastryAnchor));

    return [];
}

function getListedPages(indexText: string, term: string): number[]
{
    const listPattern = new RegExp(`${removeWhiteSpace(term)}:([\\d,]*)`);
    const match = listPattern.exec(indexText) as RegExpExecArray;

    return match[1] === "" ? [] : match[1].split(pageNumberSeparator).map(Number);
}

function getByteDifference(name: string, candidate: Buffer, reference: Buffer): string[]
{
    if (candidate.equals(reference)) return [];

    const index = getFirstDifference(candidate, reference);

    return [`${name}: candidate ${candidate.length} bytes, reference ${reference.length} bytes, first difference at byte ${index}`];
}

function getFileDifferences(name: string, candidate: Buffer, reference: Buffer): string[]
{
    if (name.endsWith(pdfExtension))
        return getPdfDifferences(candidate, reference).map((difference) => `${name}: ${difference}`);

    return getByteDifference(name, candidate, reference);
}

function getResultDifferences(candidate: ProcessResult, reference: ProcessResult): string[]
{
    const differences: string[] = [];

    if (candidate.code !== reference.code)
        differences.push(`exit code: candidate ${candidate.code}, reference ${reference.code}`);

    if (candidate.stdout !== reference.stdout)
        differences.push(`stdout: candidate ${JSON.stringify(candidate.stdout)}, reference ${JSON.stringify(reference.stdout)}`);

    if (candidate.stderr !== reference.stderr)
        differences.push(`stderr: candidate ${JSON.stringify(candidate.stderr)}, reference ${JSON.stringify(reference.stderr)}`);

    return differences;
}

function getFilesDifferences(candidate: FileSnapshot, reference: FileSnapshot): string[]
{
    const names = new Set([...candidate.keys(), ...reference.keys()]);
    const differences: string[] = [];

    for (const name of names)
    {
        const candidateFile = candidate.get(name);
        const referenceFile = reference.get(name);

        if (candidateFile === undefined)
            differences.push(`${name} exists only in the reference`);
        else if (referenceFile === undefined)
            differences.push(`${name} exists only in the candidate`);
        else
            differences.push(...getFileDifferences(name, candidateFile, referenceFile));
    }

    return differences;
}

function getCaseDifferences(candidate: CaseOutcome, reference: CaseOutcome): string[]
{
    return [...getResultDifferences(candidate.result, reference.result), ...getFilesDifferences(candidate.files, reference.files)];
}

function getHexColour(hex: string): number[]
{
    const digits = hex.slice(hexPrefixLength);
    const channels: number[] = [];

    for (let channel = 0; channel < colourChannelCount; ++channel)
        channels.push(Number.parseInt(digits.slice(channel * hexChannelLength, (channel + 1) * hexChannelLength), hexRadix) / colourChannelMax);

    return channels;
}

function getColours(content: string, pattern: RegExp): number[][]
{
    return [...content.matchAll(pattern)].map(([, red, green, blue]) => [Number(red), Number(green), Number(blue)]);
}

function isSameColour(colour: number[], expectedColour: number[]): boolean
{
    return colour.every((channel, index) => Math.abs(channel - (expectedColour.at(index) as number)) <= colourTolerance);
}

function expectColours(file: Buffer, pattern: RegExp, expectedPages: string[][] | undefined, isPresent: boolean): void
{
    const contents = getPdfPageContents(file);

    for (const [index, expectedHexes] of (expectedPages ?? []).entries())
    {
        const colours = getColours(contents.at(index) as string, pattern);

        for (const hex of expectedHexes)
            expect(colours.some((colour) => isSameColour(colour, getHexColour(hex)))).toBe(isPresent);
    }
}

function expectPageFills(file: Buffer, expectedFills: string[][] | undefined, isPresent: boolean): void
{
    expectColours(file, fillColourPattern, expectedFills, isPresent);
}

function expectPdfFacts(file: Buffer, facts: PdfFacts): void
{
    const pages = getPdfPages(file);

    expect(pages.length).toBe(facts.pages.length);

    for (const [index, expectedTexts] of facts.pages.entries())
    {
        const page = pages.at(index) as PdfPage;

        expect(Math.abs(page.width - facts.width)).toBeLessThanOrEqual(pdfSizeTolerance);
        expect(Math.abs(page.height - facts.height)).toBeLessThanOrEqual(pdfSizeTolerance);

        for (const text of expectedTexts)
            expect(page.text).toContain(removeWhiteSpace(text));

        for (const text of facts.absent?.at(index) ?? [])
            expect(page.text).not.toContain(removeWhiteSpace(text));
    }

    expectPageFills(file, facts.fills, true);
    expectPageFills(file, facts.absentFills, false);
    expectColours(file, strokeColourPattern, facts.strokes, true);

    if (facts.numImages !== undefined)
        expect(getNumPdfImages(file)).toBe(facts.numImages);
}

function getSingleImageHeight(file: Buffer): number
{
    const heights = getPdfImageHeights(file);

    expect(heights).toHaveLength(singleItem);

    return heights.at(0) as number;
}

function expectImageWithinPage(imageHeight: number): void
{
    expect(imageHeight).toBeGreaterThan(0);
    expect(imageHeight).toBeLessThanOrEqual(a4ContentHeight + pdfSizeTolerance);
}

describe("stamp conformance", () =>
{
    describe("command lane against the reference binary", () =>
    {
        for (const cliCase of referenceCases)
        {
            test(cliCase.name, async () =>
            {
                const candidate = await runCase(cliCase, stampBinary);
                const reference = await runCase(cliCase, referenceBinary);

                expect(candidate.result.code).toBe(cliCase.expectedCode);
                expect(getCaseDifferences(candidate, reference)).toEqual([]);
            }, testTimeoutMs);
        }
    });

    describe("failure lane against the candidate binary", () =>
    {
        const fixtureFiles = [...getFileSnapshot(fixtureDir).keys()];

        for (const failureCase of failureCases)
        {
            test(failureCase.name, async () =>
            {
                const outcome = await runCase(failureCase, stampBinary);

                expect(outcome.result.code).toBe(failureCase.expectedCode);
                expect(outcome.result.stderr).toBe(failureCase.stderr);

                for (const text of failureCase.stdout)
                    expect(removeWhiteSpace(removeAnsi(outcome.result.stdout))).toContain(removeWhiteSpace(text));

                if (failureCase.stdout.length === 0)
                    expect(outcome.result.stdout).toBe("");

                expect([...outcome.files.keys()]).toEqual(fixtureFiles);
            }, testTimeoutMs);
        }
    });

    describe("pdf lane against candidate facts", () =>
    {
        for (const pdfCase of pdfCases)
        {
            test(pdfCase.name, () => applyToTempDirectory(async (root) =>
            {
                pdfCase.prepare?.(root);

                const firstPdf = await runPdfCommand(root, pdfCase);
                const secondPdf = await runPdfCommand(root, pdfCase);

                expect(secondPdf.equals(firstPdf)).toBe(true);
                expectPdfFacts(firstPdf, pdfCase.output);
            }), testTimeoutMs);
        }

        test("pdf CRLF and byte order mark match the plain PDF", () => applyToTempDirectory(async (root) =>
        {
            const plainPdf = await runPdfCommand(root, plainPdfCase);

            crlfPdfCase.prepare?.(root);

            const crlfPdf = await runPdfCommand(root, crlfPdfCase);

            byteOrderMarkPdfCase.prepare?.(root);

            const byteOrderMarkPdf = await runPdfCommand(root, byteOrderMarkPdfCase);

            expect(getPdfDifferences(crlfPdf, plainPdf)).toEqual([]);
            expect(getPdfDifferences(byteOrderMarkPdf, plainPdf)).toEqual([]);
        }), testTimeoutMs);

        test(indexCase.name, () => applyToTempDirectory(async (root) =>
        {
            indexCase.prepare?.(root);

            const pages = getPdfPages(await runPdfCommand(root, indexCase));
            const firstPage = pages.at(0) as PdfPage;
            const lastPage = pages.at(lastPageIndex) as PdfPage;
            const bodyPages = getBodyPages(pages);
            const pastryPageNumbers = getIndexedPages(bodyPages, pastryTerm);
            let cursor = notFoundIndex;

            expect(firstPage.text).toContain(removeWhiteSpace(indexTitle));
            expect(lastPage.text).toContain(indexHeading);
            expect(pastryPageNumbers).toHaveLength(singleItem);

            for (const term of indexTerms)
                expect(getListedPages(lastPage.text, term)).toEqual(getIndexedPages(bodyPages, term));

            const bodyText = getDocumentText(bodyPages);

            for (let section = firstSection; section <= indexSectionCount; ++section)
            {
                const position = bodyText.indexOf(getParagraphAnchor(section, firstParagraph));

                expect(position).toBeGreaterThan(cursor);
                cursor = position;
            }
        }), testTimeoutMs);

        test(manyCase.name, () => applyToTempDirectory(async (root) =>
        {
            manyCase.prepare?.(root);

            const pages = getPdfPages(await runPdfCommand(root, manyCase));
            const documentText = getDocumentText(pages);
            let cursor = notFoundIndex;

            expect(pages.length).toBeGreaterThan(singlePageCount);

            for (let section = firstSection; section <= manySectionCount; ++section)
            {
                for (let paragraph = firstParagraph; paragraph < paragraphsPerSection; ++paragraph)
                {
                    const anchor = getParagraphAnchor(section, paragraph);
                    const position = documentText.indexOf(anchor);

                    expect(getOccurrenceCount(documentText, anchor)).toBe(singleOccurrence);
                    expect(position).toBeGreaterThan(cursor);
                    cursor = position;
                }
            }
        }), testTimeoutMs);
    });

    test("pdf tall image fits its page", () => applyToTempDirectory(async (root) =>
    {
        tallCase.prepare?.(root);

        const pdf = await runPdfCommand(root, tallCase);
        const paragraphText = removeWhiteSpace("Paragraph after the tall picture.");
        const imageHeight = getSingleImageHeight(pdf);

        expect(getOccurrenceCount(getDocumentText(getPdfPages(pdf)), paragraphText)).toBe(singleOccurrence);
        expectImageWithinPage(imageHeight);
        expect(imageHeight).toBeGreaterThanOrEqual(minimumPageFill * a4ContentHeight);
    }), testTimeoutMs);

    test("pdf tall pair fits each page", () => applyToTempDirectory(async (root) =>
    {
        tallPairCase.prepare?.(root);

        const heights = getPdfImageHeights(await runPdfCommand(root, tallPairCase));

        expect(heights).toHaveLength(tallPairImageCount);

        for (const imageHeight of heights)
            expectImageWithinPage(imageHeight);
    }), testTimeoutMs);

    test("pdf cover on one page fits its page", () => applyToTempDirectory(async (root) =>
    {
        coverCase.prepare?.(root);

        expectImageWithinPage(getSingleImageHeight(await runPdfCommand(root, coverCase)));
    }), testTimeoutMs);

    test("pdf vector plot stroke colour", () => applyToTempDirectory(async (root) =>
    {
        const pdf = await runPdfCommand(root, plotCase);
        const strokeColours = getPdfPageContents(pdf).flatMap((content) => getColours(content, strokeColourPattern));

        expect(strokeColours.some((colour) => isSameColour(colour, getHexColour(expectedStrokeColour)))).toBe(true);
    }), testTimeoutMs);

    test("pdf link target", () => applyToTempDirectory(async (root) =>
    {
        expect(getPdfText(await runPdfCommand(root, plainPdfCase))).toContain("https://example.com");
    }), testTimeoutMs);

    test("pdf box defaults heading twice", () => applyToTempDirectory(async (root) =>
    {
        const pdf = await runPdfCommand(root, boxDefaultsCase);

        expect(getOccurrenceCount(getDocumentText(getPdfPages(pdf)), removeWhiteSpace("Heading with emphasis and code"))).toBe(headingCopyCount);
    }), testTimeoutMs);

    test("pdf escaped text", () => applyToTempDirectory(async (root) =>
    {
        const pages = getPdfPages(await runPdfCommand(root, escapedCase));
        const coverPage = pages.at(0) as PdfPage;
        const contentsPage = pages.at(1) as PdfPage;
        const indexPage = pages.at(lastPageIndex) as PdfPage;
        let cursor = notFoundIndex;

        expect(coverPage.text).toContain(removeWhiteSpace("Volume_One *Draft*"));
        expect(coverPage.text).toContain(removeWhiteSpace("Price [low] #1"));
        expect(contentsPage.text).toContain(removeWhiteSpace("Snake_case *Star* 3"));
        expect(contentsPage.text).toContain(removeWhiteSpace("Skipped Level 3"));
        expect(contentsPage.text).toContain(removeWhiteSpace("Second Level 3"));

        for (const term of escapedIndexOrder)
        {
            const position = indexPage.text.indexOf(removeWhiteSpace(term));

            expect(position).toBeGreaterThan(cursor);
            cursor = position;
        }
    }), testTimeoutMs);

    test("pdf empty values contents title", () => applyToTempDirectory(async (root) =>
    {
        const pages = getPdfPages(await runPdfCommand(root, emptyValuesCase));

        expect((pages.at(1) as PdfPage).text).toContain(removeWhiteSpace("Table of Contents"));
    }), testTimeoutMs);

    test("pdf index class keeps every chapter", () => applyToTempDirectory(async (root) =>
    {
        const documentText = getDocumentText(getPdfPages(await runPdfCommand(root, indexClassCase)));

        expect(documentText).toContain(removeWhiteSpace("Text of chapter one."));
        expect(documentText).toContain(removeWhiteSpace("Text of the notes chapter."));
    }), testTimeoutMs);

    test("pdf tall diagram labels share a page", () => applyToTempDirectory(async (root) =>
    {
        tallDiagramCase.prepare?.(root);

        const pages = getPdfPages(await runPdfCommand(root, tallDiagramCase));

        expect(pages.some((page) => page.text.includes(removeWhiteSpace("Node 1")) && page.text.includes(removeWhiteSpace("Node 40")))).toBe(true);
    }), testTimeoutMs);

    test(changedWordCase.name, async () =>
    {
        const original = await runCase(plainPdfCase, stampBinary);
        const changed = await runCase(changedWordCase, stampBinary);
        const originalPdf = original.files.get(outputFile) as Buffer;
        const changedPdf = changed.files.get(outputFile) as Buffer;

        expect(getPdfDifferences(changedPdf, originalPdf).length).toBeGreaterThan(0);
    }, testTimeoutMs);

    test("a changed byte is a difference", () =>
    {
        expect(getFileDifferences(byteSampleName, Buffer.from([0, 1, 2]), Buffer.from([0, 1, 3]))).toHaveLength(singleItem);
    });
});
