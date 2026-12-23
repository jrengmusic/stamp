import { readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { crc32, deflateSync } from "node:zlib";

export interface PdfFacts
{
    width: number;
    height: number;
    pages: string[][];
    absent?: string[][];
    fills?: string[][];
    absentFills?: string[][];
    strokes?: string[][];
    numImages?: number;
}

export interface CliCase
{
    name: string;
    args: string[];
    expectedCode: number;
    prepare?: (folder: string) => void;
}

interface PdfCase extends CliCase
{
    output: PdfFacts;
}

interface FailureCase extends CliCase
{
    stderr: string;
    stdout: string[];
}

export const outputFile = "out.pdf";
const successExitCode = 0;
const failureExitCode = 1;
const rootMask = "<root>";
const absentManual = "absent.md";
const absentCss = "absent.css";
const plainManual = "plain.md";
const plainCrlfManual = "plain-crlf.md";
const plainBomManual = "plain-bom.md";
const metadataManual = "metadata.md";
const cssManual = "css.md";
const missingCssManual = "missing-css.md";
const invalidCssManual = "invalid-css.md";
const unknownSizeManual = "unknown-size.md";
const unknownFontManual = "unknown-font.md";
const unknownColourManual = "unknown-colour.md";
const boxDefaultsManual = "box-defaults.md";
const escapedManual = "escaped.md";
const emptyValuesManual = "empty-values.md";
const indexClassManual = "index-class.md";
const tallPairManual = "tall-pair.md";
const tallDiagramManual = "tall-diagram.md";
const shapesManual = "shapes.md";
const pagesManual = "pages.md";
const imagesManual = "images.md";
const indexManual = "index.md";
const manyManual = "many.md";
const coverImage = "cover.png";
const pictureImage = "pic.png";
const coverManual = "cover-page.md";
const tallManual = "tall.md";
const plotManual = "plot.md";
const tallImage = "tall.png";
const tallCoverImage = "tall-cover.png";
const coverWidth = 1200;
const coverHeight = 1900;
const tallPictureWidth = 400;
const tallPictureHeight = 2000;
const unwritableOutput = "missing-folder/out.pdf";
const crlfNewline = "\r\n";
const byteOrderMark = "\uFEFF";
export const indexTitle = "Index Fixture";
export const indexSectionCount = 12;
export const manySectionCount = 30;
export const paragraphsPerSection = 10;
export const sectionTerm = "Alpha";
export const pastryTerm = "Éclair";
export const pastryAnchor = "served here.";
const pastrySentence = `${pastryTerm} is ${pastryAnchor}`;
const pastrySection = 2;
export const indexTerms = [sectionTerm, pastryTerm, "Missing Term"];
const sentence = "Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor incididunt ut labore et dolore magna aliqua.";
const pngSignature = Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]);
const pngWidth = 64;
const pngHeight = 48;
const pngHeaderLength = 13;
const pngBitDepth = 8;
const pngColourTypeRgb = 2;
const pngRgbBytesPerPixel = 3;
const pngFilterByteLength = 1;
const pngChannelMax = 255;
const pngBlueLevel = 128;
const pngChunkFieldLength = 4;
const pngWidthOffset = 0;
const pngHeightOffset = 4;
const pngBitDepthOffset = 8;
const pngColourTypeOffset = 9;
const pngGreenOffset = 1;
const pngBlueOffset = 2;
const flowStepCount = 40;
export const a4Size = { width: 595.276, height: 841.89 };
const letterSize = { width: 612, height: 792 };

export function maskText(text: string, root: string): string
{
    return text.replaceAll(root, rootMask);
}

function replaceText(file: string, findText: string, newText: string): void
{
    const text = readFileSync(file, "utf8");

    if (!text.includes(findText))
        throw new Error(`${file} does not hold ${findText}`);

    writeFileSync(file, text.replace(findText, () => newText));
}

function writeCopy(folder: string, sourceName: string, targetName: string, transform: (text: string) => string): void
{
    writeFileSync(join(folder, targetName), transform(readFileSync(join(folder, sourceName), "utf8")));
}

function getPngChunk(type: string, data: Buffer): Buffer
{
    const length = Buffer.alloc(pngChunkFieldLength);
    const checksum = Buffer.alloc(pngChunkFieldLength);
    const typeBytes = Buffer.from(type, "latin1");

    length.writeUInt32BE(data.length);
    checksum.writeUInt32BE(crc32(Buffer.concat([typeBytes, data])));

    return Buffer.concat([length, typeBytes, data, checksum]);
}

function getPngHeader(width: number, height: number): Buffer
{
    const header = Buffer.alloc(pngHeaderLength);

    header.writeUInt32BE(width, pngWidthOffset);
    header.writeUInt32BE(height, pngHeightOffset);
    header.writeUInt8(pngBitDepth, pngBitDepthOffset);
    header.writeUInt8(pngColourTypeRgb, pngColourTypeOffset);

    return header;
}

function getGradientScanlines(width: number, height: number): Buffer
{
    const rowLength = pngFilterByteLength + width * pngRgbBytesPerPixel;
    const scanlines = Buffer.alloc(height * rowLength);

    for (let row = 0; row < height; ++row)
    {
        for (let column = 0; column < width; ++column)
        {
            const pixel = row * rowLength + pngFilterByteLength + column * pngRgbBytesPerPixel;

            scanlines[pixel] = Math.round(column * pngChannelMax / (width - 1));
            scanlines[pixel + pngGreenOffset] = Math.round(row * pngChannelMax / (height - 1));
            scanlines[pixel + pngBlueOffset] = pngBlueLevel;
        }
    }

    return scanlines;
}

function writePng(file: string, width = pngWidth, height = pngHeight): void
{
    writeFileSync(file, Buffer.concat([
        pngSignature,
        getPngChunk("IHDR", getPngHeader(width, height)),
        getPngChunk("IDAT", deflateSync(getGradientScanlines(width, height))),
        getPngChunk("IEND", Buffer.alloc(0)),
    ]));
}

function getParagraph(section: number, paragraph: number): string
{
    const sectionSentence = paragraph === 0 ? ` ${sectionTerm} opens the section.` : "";
    const pastrySentenceText = section === pastrySection && paragraph === 1 ? ` ${pastrySentence}` : "";

    return `Section ${section} paragraph ${paragraph}. ${sentence}${sectionSentence}${pastrySentenceText}`;
}

function getSectionsText(sectionCount: number): string
{
    const blocks: string[] = [];

    for (let section = 1; section <= sectionCount; ++section)
    {
        blocks.push(`# Section ${section}`);

        for (let paragraph = 0; paragraph < paragraphsPerSection; ++paragraph)
            blocks.push(getParagraph(section, paragraph));
    }

    return `${blocks.join("\n\n")}\n`;
}

function getIndexText(): string
{
    const termLines = indexTerms.map((term) => `- ${term}`);

    return ["---", `title: ${indexTitle}`, "index:", ...termLines, "---", "", getSectionsText(indexSectionCount)].join("\n");
}

function getFlowText(): string
{
    const stepLines: string[] = [];

    for (let step = 1; step < flowStepCount; ++step)
        stepLines.push(`    A${step}[Node ${step}] --> A${step + 1}[Node ${step + 1}]`);

    return ["# Tall Diagram", "", "```mermaid", "flowchart TD", ...stepLines, "```", ""].join("\n");
}

function createManualCase(name: string, manual: string, prepare?: (folder: string) => void): CliCase
{
    return {
        name,
        args: [manual, outputFile],
        expectedCode: successExitCode,
        prepare,
    };
}

function createPdfCase(name: string, manual: string, output: PdfFacts, prepare?: (folder: string) => void): PdfCase
{
    return { ...createManualCase(name, manual, prepare), output };
}

function createCommandCase(name: string, args: string[], expectedCode: number): CliCase
{
    return { name, args, expectedCode };
}

const plainFacts: PdfFacts = {
    ...a4Size,
    pages: [[
        "Plain Heading",
        "Paragraph two follows the first one.",
        "Third Level",
        "Nested ordered item",
        "A block quote holding a short sentence.",
        "alpha",
        "Paragraph one with emphasis, strong text, inline code, and a link.",
        "int answer { 42 };",
    ]],
};

export const plainPdfCase = createPdfCase("pdf plain markdown", plainManual, plainFacts);

export const crlfPdfCase = createPdfCase("pdf CRLF line endings", plainCrlfManual, plainFacts, (folder) =>
    writeCopy(folder, plainManual, plainCrlfManual, (text) => text.replaceAll("\n", crlfNewline)));

export const byteOrderMarkPdfCase = createPdfCase("pdf UTF-8 byte order mark", plainBomManual, plainFacts, (folder) =>
    writeCopy(folder, plainManual, plainBomManual, (text) => `${byteOrderMark}${text}`));

export const changedWordCase = createManualCase("pdf changed word", plainManual, (folder) =>
    replaceText(join(folder, plainManual), "Paragraph one", "Paragraph uno"));

export const indexCase = createManualCase("pdf index layout", indexManual, (folder) =>
    writeFileSync(join(folder, indexManual), getIndexText()));

export const manyCase = createManualCase("pdf many pages layout", manyManual, (folder) =>
    writeFileSync(join(folder, manyManual), getSectionsText(manySectionCount)));

const metadataCase = createPdfCase("pdf metadata", metadataManual, {
    ...a4Size,
    pages: [
        ["Fixture Title", "Fixture Subtitle"],
        ["Contents", "Chapter One 3", "Section A", "Section B", "Chapter Two 3"],
        ["Opening paragraph of the first chapter", "Text of the deep section."],
    ],
    absent: [[], ["Table of Contents", "Deep Section"], []],
}, (folder) => writePng(join(folder, coverImage)));

const cssCase = createPdfCase("pdf css", cssManual, {
    ...letterSize,
    pages: [
        ["Style Fixture"],
        ["STYLED CHAPTER", "Styled Chapter", "Paragraph under the styled section.", "2"],
    ],
    absent: [["1"], []],
    fills: [[], ["#ababab"]],
});

const pagesCase = createPdfCase("pdf page types", pagesManual, {
    ...letterSize,
    pages: [
        ["Table of Contents", "Chapter One 2"],
        ["CHAPTER ONE", "Text of the first chapter.", "Text of the unlisted section."],
        ["BACK COVER", "Text of the back cover page."],
    ],
    absent: [["Unlisted Section", "Back Cover"], [], []],
});

const imagesCase = createPdfCase("pdf images", imagesManual, {
    ...a4Size,
    pages: [["Images", "Start", "End"]],
    numImages: 1,
    fills: [["#4477aa"]],
}, (folder) => writePng(join(folder, pictureImage)));

export const coverCase = createPdfCase("pdf cover on one page", coverManual, {
    ...a4Size,
    pages: [
        ["Cover Title", "Cover Subtitle"],
        ["Chapter One", "Text of chapter one."],
    ],
    numImages: 1,
}, (folder) => writePng(join(folder, tallCoverImage), coverWidth, coverHeight));

export const tallCase = createPdfCase("pdf tall image", tallManual, {
    ...a4Size,
    pages: [["Tall Heading"], [], ["Paragraph after the tall picture."]],
    numImages: 1,
}, (folder) => writePng(join(folder, tallImage), tallPictureWidth, tallPictureHeight));

export const tallPairCase = createPdfCase("pdf tall pair", tallPairManual, {
    ...a4Size,
    pages: [["Tall Pair"], [], []],
}, (folder) => writePng(join(folder, tallImage), tallPictureWidth, tallPictureHeight));

export const tallDiagramCase = createManualCase("pdf tall diagram", tallDiagramManual, (folder) =>
    writeFileSync(join(folder, tallDiagramManual), getFlowText()));

export const plotCase = createPdfCase("pdf vector plot", plotManual, {
    ...a4Size,
    pages: [["Vector Plot"]],
    numImages: 0,
});

export const boxDefaultsCase = createPdfCase("pdf box defaults", boxDefaultsManual, {
    ...a4Size,
    pages: [["Heading with emphasis and code", "1"]],
    fills: [["#336699"]],
});

export const shapesCase = createPdfCase("pdf svg shapes", shapesManual, {
    ...a4Size,
    pages: [["Shapes"]],
    fills: [["#ff0000", "#00aa00", "#000000"]],
    absentFills: [["#123456"]],
    strokes: [["#0000ff"]],
});

export const escapedCase = createManualCase("pdf escaped text", escapedManual);

export const emptyValuesCase = createManualCase("pdf empty values", emptyValuesManual);

export const indexClassCase = createManualCase("pdf index class", indexClassManual);

export const pdfCases: PdfCase[] = [
    plainPdfCase,
    metadataCase,
    cssCase,
    pagesCase,
    imagesCase,
    coverCase,
    tallCase,
    tallPairCase,
    plotCase,
    boxDefaultsCase,
    shapesCase,
    crlfPdfCase,
    byteOrderMarkPdfCase,
];

export const referenceCases: CliCase[] = [
    createCommandCase("input file does not exist", [absentManual, outputFile], failureExitCode),
];

const helpTexts = ["Simply Turns Any Markdown into PDF.", "stamp <input.md> <output.pdf>", "Markdown file to read.", "PDF file to write."];

const helpCases: FailureCase[] = [
    { ...createCommandCase("no argument", [], failureExitCode), stderr: "", stdout: helpTexts },
    { ...createCommandCase("one argument", [plainManual], failureExitCode), stderr: "", stdout: helpTexts },
    { ...createCommandCase("three arguments", [plainManual, outputFile, "extra.pdf"], failureExitCode), stderr: "", stdout: helpTexts },
];

export const failureCases: FailureCase[] = [
    ...helpCases,
    {
        name: "css file does not exist",
        args: [missingCssManual, outputFile],
        expectedCode: failureExitCode,
        stderr: `Could not find file: ${rootMask}/${absentCss}\n`,
        stdout: [],
    },
    {
        name: "output path cannot be written",
        args: [plainManual, unwritableOutput],
        expectedCode: failureExitCode,
        stderr: `Could not write file: ${rootMask}/${unwritableOutput}\n`,
        stdout: [],
    },
    {
        name: "css is invalid",
        args: [invalidCssManual, outputFile],
        expectedCode: failureExitCode,
        stderr: `Invalid stylesheet: ${rootMask}/invalid.css\n`,
        stdout: [],
    },
    {
        name: "page size is unknown",
        args: [unknownSizeManual, outputFile],
        expectedCode: failureExitCode,
        stderr: "Unknown page size: tabloid2\n",
        stdout: [],
    },
    {
        name: "font family is unknown",
        args: [unknownFontManual, outputFile],
        expectedCode: failureExitCode,
        stderr: "Unknown font family: --absentFont\n",
        stdout: [],
    },
    {
        name: "colour is unknown",
        args: [unknownColourManual, outputFile],
        expectedCode: failureExitCode,
        stderr: "Unknown colour: absentColour\n",
        stdout: [],
    },
];
