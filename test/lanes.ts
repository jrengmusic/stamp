import { cpSync, mkdtempSync, readdirSync, readFileSync, realpathSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join, relative, resolve } from "node:path";
import { inflateSync } from "node:zlib";

export interface ProcessResult
{
    code: number;
    stdout: string;
    stderr: string;
}

export type FileSnapshot = Map<string, Buffer>;

type PdfEntry = [offset: number, text: string];

type PdfObjects = Map<string, string>;

type PdfMatrix = number[];

interface PdfGlyph
{
    x: number;
    y: number;
    text: string;
}

export interface PdfPage
{
    width: number;
    height: number;
    text: string;
}

interface PdfContentContext
{
    objects: PdfObjects;
    resources: Map<string, string>;
    fontCodes: Map<string, Map<string, string>>;
}

interface PdfContentState
{
    context: PdfContentContext;
    current: PdfMatrix;
    textMatrix: PdfMatrix;
    stack: PdfMatrix[];
    fontName: string;
    glyphs: PdfGlyph[];
}

interface PdfOperatorGroups
{
    operands: string;
    operator: string;
}

type PdfOperation = (state: PdfContentState, operands: string[]) => void;

const testDir = import.meta.dir;
const projectDir = join(testDir, "..");
export const fixtureDir = join(testDir, "fixture");
const defaultStampBinary = join(projectDir, "Builds", "Release", "stamp");
const defaultReferenceBinary = join(projectDir, "..", "jam", "cli-backup", "stamp");
const temporaryPrefix = "stamp-suite-";
const ansiBannerPattern = /\x1b\[[0-9;]*m[\s\S]*? v0\.0\.1\r?\n/g;
const debugLogPattern = /^\d+\.\d{3} [0-9a-f]+ .*\r?\n/gm;
const processTimeoutMs = 120000;
const pdfCompressedOnlyMessage = "compressed bytes only";
const pdfObjectLabel = "object ";
const pdfObjectSource = "(\\d+) (\\d+) obj\\s";
const pdfStreamKeyword = "stream\n";
const pdfPayloadSeparator = "\n%payload\n";
const pdfEndObjectKeyword = "endobj";
const pdfTrailerKeyword = "trailer";
const pdfFlateFilter = "/FlateDecode";
const pdfLengthPattern = /\/Length\s+(\d+)/;
const pdfLengthTokenPattern = /\/Length\s+\d+/g;
const pdfStartXrefPattern = /startxref\n\d+\n/;
const pdfCatalogType = "/Type /Catalog";
const pdfFormSubtype = "/Subtype /Form";
const pdfImageSubtype = "/Subtype /Image";
const pdfRgbColourSpace = "/ColorSpace /DeviceRGB";
const pdfMediaBoxPattern = /\/MediaBox \[0 0 ([\d.]+) ([\d.]+) \]/;
const pdfKidsPattern = /\/Kids \[([^\]]*)\]/;
const pdfKidNumberPattern = /(\d+) 0 R/g;
const pdfCatalogPagesPattern = /\/Pages (\d+) 0 R/;
const pdfPageResourcesPattern = /\/Resources (\d+) 0 R/;
const pdfPageContentsPattern = /\/Contents (\d+) 0 R/;
const pdfResourceEntryPattern = /\/([^\s\/<>\[\]]+) (\d+) 0 R/g;
const pdfToUnicodePattern = /\/ToUnicode (\d+) 0 R/;
const pdfBfCharBlockPattern = /beginbfchar([\s\S]*?)endbfchar/g;
const pdfBfCharEntryPattern = /<([0-9A-Fa-f]+)> <([0-9A-Fa-f]+)>/g;
const pdfOperatorPattern = /(?<![^\s])(?<operands>(?:(?:[-\d.]+|\/[^\s\/<>\[\]()]+|<[0-9A-Fa-f]*>)\s+)*)(?<operator>q|Q|cm|Tm|Tf|Tj|Do)(?![^\s])/g;
const pdfXObjectPattern = /\/([^\s\/<>\[\]()]+)\s+Do/g;
const pdfImagePlacementPattern = /[-\d.]+ [-\d.]+ [-\d.]+ ([-\d.]+) [-\d.]+ [-\d.]+ cm\n[-\d.]+ [-\d.]+ [-\d.]+ ([-\d.]+) [-\d.]+ [-\d.]+ cm\n(?:\/\S+ gs\n)?\/\S+ Do\n/g;
const pdfIdentityMatrix: PdfMatrix = [1, 0, 0, 1, 0, 0];
const pdfTranslateX = 4;
const pdfTranslateY = 5;
const lineTolerance = 1;
const pdfHexRadix = 16;
const pdfUnicodeUnitLength = 4;
const whiteSpacePattern = /\s/g;
const operandSeparatorPattern = /\s+/;
const ansiPattern = /\x1b\[[0-9;]*m/g;

const contextLength = 40;
export const testTimeoutMs = 3 * processTimeoutMs;
export const stampBinary = resolve(process.env.STAMP_BINARY ?? defaultStampBinary);
export const referenceBinary = resolve(process.env.STAMP_REFERENCE_BINARY ?? defaultReferenceBinary);
const stripDebugOutputEnabled = process.env.STAMP_STRIP_DEBUG_BANNER === "1";

function stripDebugOutput(text: string): string
{
    return stripDebugOutputEnabled ? text.replace(ansiBannerPattern, "").replace(debugLogPattern, "") : text;
}

export function removeWhiteSpace(text: string): string
{
    return text.replace(whiteSpacePattern, "");
}

export function removeAnsi(text: string): string
{
    return text.replace(ansiPattern, "");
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

    const [stdoutText, stderrText, code] = await Promise.all([
        new Response(proc.stdout).text(),
        new Response(proc.stderr).text(),
        proc.exited,
    ]);

    if (proc.signalCode !== null)
        throw new Error(`${binary} ${args.join(" ")} ended by ${proc.signalCode}: ${stderrText}`);

    return { code, stdout: stripDebugOutput(stdoutText), stderr: stripDebugOutput(stderrText) };
}

function getContext(text: string, index: number): string
{
    return JSON.stringify(text.slice(Math.max(0, index - contextLength), index + contextLength));
}

export function getFirstDifference(candidate: ArrayLike<string | number>, reference: ArrayLike<string | number>): number
{
    const length = Math.min(candidate.length, reference.length);
    let index = 0;

    while (index < length && candidate[index] === reference[index])
        index += 1;

    return index;
}

function getEntryDifference(candidateEntry: PdfEntry, referenceEntry: PdfEntry): string
{
    const [candidateOffset, candidateText] = candidateEntry;
    const [referenceOffset, referenceText] = referenceEntry;
    const label = candidateText.slice(0, candidateText.indexOf("\n"));
    const index = getFirstDifference(candidateText, referenceText);

    return `${label} at ${candidateOffset} (reference ${referenceOffset}): candidate ${getContext(candidateText, index)}, reference ${getContext(referenceText, index)}`;
}

function getEntryDifferences(candidateEntries: PdfEntry[], referenceEntries: PdfEntry[]): string[]
{
    const differences: string[] = [];
    const comparedCount = Math.min(candidateEntries.length, referenceEntries.length);

    if (candidateEntries.length !== referenceEntries.length)
        differences.push(`entry count: candidate ${candidateEntries.length}, reference ${referenceEntries.length}`);

    for (let index = 0; index < comparedCount; ++index)
    {
        const candidateEntry = candidateEntries[index];
        const referenceEntry = referenceEntries[index];

        if (candidateEntry[1] !== referenceEntry[1])
            differences.push(getEntryDifference(candidateEntry, referenceEntry));
    }

    return differences;
}

function getPdfLength(dictionary: string): number
{
    const match = pdfLengthPattern.exec(dictionary);

    if (match === null)
        throw new Error(`PDF stream has no /Length: ${dictionary}`);

    return Number(match[1]);
}

function getStreamPayload(bytes: Buffer, dictionary: string): string
{
    const payload = dictionary.includes(pdfFlateFilter) ? inflateSync(bytes) : bytes;

    return payload.toString("latin1");
}

function getObjectText(objectNumber: string, dictionary: string, payload: string): string
{
    return `${pdfObjectLabel}${objectNumber}\n${dictionary.replace(pdfLengthTokenPattern, "").trim()}${pdfPayloadSeparator}${payload}`;
}

function isStreamObject(text: string, bodyStart: number, streamIndex: number): boolean
{
    return streamIndex >= 0 && text.lastIndexOf(pdfEndObjectKeyword, streamIndex) < bodyStart;
}

function getPdfTrailer(text: string): PdfEntry
{
    const offset = text.lastIndexOf(pdfTrailerKeyword);

    return [offset, text.slice(offset).replace(pdfStartXrefPattern, "")];
}

function getPdfEntries(file: Buffer): PdfEntry[]
{
    const text = file.toString("latin1");
    const headerPattern = new RegExp(pdfObjectSource, "g");
    const entries: PdfEntry[] = [];

    for (let header = headerPattern.exec(text); header !== null; header = headerPattern.exec(text))
    {
        const bodyStart = header.index + header[0].length;
        const streamIndex = text.indexOf(pdfStreamKeyword, bodyStart);

        if (isStreamObject(text, bodyStart, streamIndex))
        {
            const dictionary = text.slice(bodyStart, streamIndex);
            const dataStart = streamIndex + pdfStreamKeyword.length;
            const dataEnd = dataStart + getPdfLength(dictionary);
            const payload = getStreamPayload(file.subarray(dataStart, dataEnd), dictionary);

            headerPattern.lastIndex = dataEnd;
            entries.push([header.index, getObjectText(header[1], dictionary, payload)]);
        }
        else
        {
            const body = text.slice(bodyStart, text.indexOf(pdfEndObjectKeyword, bodyStart));

            entries.push([header.index, getObjectText(header[1], body, "")]);
        }
    }

    entries.push(getPdfTrailer(text));

    return entries;
}

export function getPdfDifferences(candidate: Buffer, reference: Buffer): string[]
{
    if (candidate.equals(reference))
        return [];

    const differences = getEntryDifferences(getPdfEntries(candidate), getPdfEntries(reference));

    if (differences.length === 0)
        console.log(pdfCompressedOnlyMessage);

    return differences;
}

export function getPdfText(file: Buffer): string
{
    return getPdfEntries(file).map(([, text]) => text).join("");
}

function getObjectMap(file: Buffer): PdfObjects
{
    const objects: PdfObjects = new Map();

    for (const [, text] of getPdfEntries(file))
        if (text.startsWith(pdfObjectLabel))
            objects.set(text.slice(pdfObjectLabel.length, text.indexOf("\n")), text);

    return objects;
}

function getObject(objects: PdfObjects, objectNumber: string): string
{
    const objectText = objects.get(objectNumber);

    if (objectText === undefined)
        throw new Error(`PDF has no object ${objectNumber}`);

    return objectText;
}

function getObjectDictionary(objectText: string): string
{
    const dictionaryStart = objectText.indexOf("\n") + 1;

    return objectText.slice(dictionaryStart, objectText.indexOf(pdfPayloadSeparator));
}

function getObjectPayload(objectText: string): string
{
    return objectText.slice(objectText.indexOf(pdfPayloadSeparator) + pdfPayloadSeparator.length);
}

function getMatch(text: string, pattern: RegExp): RegExpExecArray
{
    const match = pattern.exec(text);

    if (match === null)
        throw new Error(`PDF text does not match ${pattern.source}`);

    return match;
}

function findObjectNumber(objects: PdfObjects, dictionaryPart: string): string
{
    for (const [objectNumber, objectText] of objects)
        if (getObjectDictionary(objectText).includes(dictionaryPart))
            return objectNumber;

    throw new Error(`PDF has no object with ${dictionaryPart}`);
}

function getUnicodeText(hex: string): string
{
    let text = "";

    for (let unit = 0; unit < hex.length; unit += pdfUnicodeUnitLength)
        text += String.fromCharCode(Number.parseInt(hex.slice(unit, unit + pdfUnicodeUnitLength), pdfHexRadix));

    return text;
}

function getCodeMap(toUnicodePayload: string): Map<string, string>
{
    const codes = new Map<string, string>();

    for (const [, block] of toUnicodePayload.matchAll(pdfBfCharBlockPattern))
        for (const [, code, unicode] of block.matchAll(pdfBfCharEntryPattern))
            codes.set(code.toLowerCase(), getUnicodeText(unicode));

    return codes;
}

function getFontCodes(objects: PdfObjects, resources: Map<string, string>): Map<string, Map<string, string>>
{
    const fontCodes = new Map<string, Map<string, string>>();

    for (const [name, objectNumber] of resources)
    {
        const toUnicode = pdfToUnicodePattern.exec(getObjectDictionary(getObject(objects, objectNumber)));

        if (toUnicode !== null)
            fontCodes.set(name, getCodeMap(getObjectPayload(getObject(objects, toUnicode[1]))));
    }

    return fontCodes;
}

function getResourceNumbers(objects: PdfObjects, objectNumber: string): Map<string, string>
{
    const resources = new Map<string, string>();

    for (const [, name, referenced] of getObjectDictionary(getObject(objects, objectNumber)).matchAll(pdfResourceEntryPattern))
        resources.set(name, referenced);

    return resources;
}

function getResource(resources: Map<string, string>, name: string): string
{
    const objectNumber = resources.get(name);

    if (objectNumber === undefined)
        throw new Error(`PDF resources have no /${name}`);

    return objectNumber;
}

function getCodeText(fontCodes: Map<string, Map<string, string>>, fontName: string, code: string): string
{
    const codes = fontCodes.get(fontName);

    if (codes === undefined)
        throw new Error(`PDF font /${fontName} has no ToUnicode map`);

    const text = codes.get(code.toLowerCase());

    if (text === undefined)
        throw new Error(`PDF font /${fontName} has no text for code ${code}`);

    return text;
}

function getProduct(first: PdfMatrix, second: PdfMatrix): PdfMatrix
{
    const [a1, b1, c1, d1, e1, f1] = first;
    const [a2, b2, c2, d2, e2, f2] = second;

    return [
        a1 * a2 + b1 * c2,
        a1 * b2 + b1 * d2,
        c1 * a2 + d1 * c2,
        c1 * b2 + d1 * d2,
        e1 * a2 + f1 * c2 + e2,
        e1 * b2 + f1 * d2 + f2,
    ];
}

function getMatrix(operands: string[]): PdfMatrix
{
    return operands.map(Number);
}

function getGlyph(state: PdfContentState, hexCode: string): PdfGlyph
{
    const position = getProduct(state.textMatrix, state.current);

    return {
        x: position.at(pdfTranslateX) as number,
        y: position.at(pdfTranslateY) as number,
        text: getCodeText(state.context.fontCodes, state.fontName, hexCode),
    };
}

function getXObjectGlyphs(state: PdfContentState, name: string): PdfGlyph[]
{
    const objectText = getObject(state.context.objects, getResource(state.context.resources, name));

    return getObjectDictionary(objectText).includes(pdfFormSubtype)
        ? getContentGlyphs(getObjectPayload(objectText), state.context, state.current)
        : [];
}

const pdfOperations: Record<string, PdfOperation> = {
    q: (state) => state.stack.push(state.current),
    Q: (state) => {
        state.current = state.stack.pop() as PdfMatrix;
    },
    cm: (state, operands) => {
        state.current = getProduct(getMatrix(operands), state.current);
    },
    Tm: (state, operands) => {
        state.textMatrix = getMatrix(operands);
    },
    Tf: (state, operands) => {
        state.fontName = operands[0].slice(1);
    },
    Tj: (state, operands) => {
        state.glyphs.push(getGlyph(state, operands[0].slice(1, -1)));
    },
    Do: (state, operands) => {
        state.glyphs.push(...getXObjectGlyphs(state, operands[0].slice(1)));
    },
};

function setContentState(state: PdfContentState, groups: PdfOperatorGroups): void
{
    const operands = groups.operands.trim().split(operandSeparatorPattern);

    (pdfOperations[groups.operator] as PdfOperation)(state, operands);
}

function getContentGlyphs(content: string, context: PdfContentContext, startMatrix: PdfMatrix): PdfGlyph[]
{
    const state: PdfContentState = {
        context,
        current: startMatrix,
        textMatrix: pdfIdentityMatrix,
        stack: [],
        fontName: "",
        glyphs: [],
    };

    for (const match of content.matchAll(pdfOperatorPattern))
        setContentState(state, match.groups as PdfOperatorGroups);

    return state.glyphs;
}

function getLines(glyphs: PdfGlyph[]): PdfGlyph[][]
{
    const sorted = [...glyphs].sort((left, right) => right.y - left.y);
    const lines: PdfGlyph[][] = [];

    for (const glyph of sorted)
    {
        if (lines.length === 0 || Math.abs((lines.at(-1) as PdfGlyph[])[0].y - glyph.y) > lineTolerance)
            lines.push([glyph]);
        else
            (lines.at(-1) as PdfGlyph[]).push(glyph);
    }

    return lines;
}

function getReadingText(glyphs: PdfGlyph[]): string
{
    return getLines(glyphs)
        .map((line) => [...line].sort((left, right) => left.x - right.x).map((glyph) => glyph.text).join(""))
        .join("");
}

function getPageResources(objects: PdfObjects, pageNumber: string): Map<string, string>
{
    const pageDictionary = getObjectDictionary(getObject(objects, pageNumber));

    return getResourceNumbers(objects, getMatch(pageDictionary, pdfPageResourcesPattern)[1]);
}

function getPageContents(objects: PdfObjects, pageNumber: string): string
{
    const pageDictionary = getObjectDictionary(getObject(objects, pageNumber));

    return getObjectPayload(getObject(objects, getMatch(pageDictionary, pdfPageContentsPattern)[1]));
}

function getFormPayload(objects: PdfObjects, resources: Map<string, string>, name: string): string
{
    const objectText = getObject(objects, getResource(resources, name));

    if (!getObjectDictionary(objectText).includes(pdfFormSubtype))
        return "";

    const payload = getObjectPayload(objectText);

    return `${payload}${getFormPayloads(objects, resources, payload)}`;
}

function getFormPayloads(objects: PdfObjects, resources: Map<string, string>, content: string): string
{
    return [...content.matchAll(pdfXObjectPattern)].map(([, name]) => getFormPayload(objects, resources, name)).join("");
}

function getPdfPage(objects: PdfObjects, pageNumber: string): PdfPage
{
    const mediaBox = getMatch(getObjectDictionary(getObject(objects, pageNumber)), pdfMediaBoxPattern);
    const resources = getPageResources(objects, pageNumber);
    const fontCodes = getFontCodes(objects, resources);
    const glyphs = getContentGlyphs(getPageContents(objects, pageNumber), { objects, resources, fontCodes }, pdfIdentityMatrix);

    return {
        width: Number(mediaBox[1]),
        height: Number(mediaBox[2]),
        text: removeWhiteSpace(getReadingText(glyphs)),
    };
}

function getPageNumbers(objects: PdfObjects): string[]
{
    const catalogDictionary = getObjectDictionary(getObject(objects, findObjectNumber(objects, pdfCatalogType)));
    const pagesDictionary = getObjectDictionary(getObject(objects, getMatch(catalogDictionary, pdfCatalogPagesPattern)[1]));
    const kids = getMatch(pagesDictionary, pdfKidsPattern)[1];

    return [...kids.matchAll(pdfKidNumberPattern)].map(([, pageNumber]) => pageNumber);
}

export function getPdfPages(file: Buffer): PdfPage[]
{
    const objects = getObjectMap(file);

    return getPageNumbers(objects).map((pageNumber) => getPdfPage(objects, pageNumber));
}

export function getPdfPageContents(file: Buffer): string[]
{
    const objects = getObjectMap(file);

    return getPageNumbers(objects).map((pageNumber) =>
    {
        const contents = getPageContents(objects, pageNumber);

        return `${contents}${getFormPayloads(objects, getPageResources(objects, pageNumber), contents)}`;
    });
}

export function getPdfImageHeights(file: Buffer): number[]
{
    return getPdfPageContents(file).flatMap((content) =>
        [...content.matchAll(pdfImagePlacementPattern)].map(([, firstScale, secondScale]) => Math.abs(Number(firstScale) * Number(secondScale))));
}

export function getNumPdfImages(file: Buffer): number
{
    return getPdfEntries(file)
        .filter(([, text]) => getObjectDictionary(text).includes(pdfImageSubtype) && getObjectDictionary(text).includes(pdfRgbColourSpace))
        .length;
}
