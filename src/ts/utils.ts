// utils file, holds a handful of utility functions

// this is the Jenkins one-at-a-time hash function!
//   https://en.wikipedia.org/wiki/Jenkins_hash_function
//! NOTE: this may result in hash collisions, as far as I've tested 
//!   there have been none but be aware in case of future issues
export function genHash(str: string) {
    let hash = 0;
    for (var i = 0; i < str.length; i++) {
        hash += str.charCodeAt(i);
        hash += hash << 10;
        hash ^= hash >> 6;
    }

    hash += hash << 3;
    hash ^= hash << 11;
    hash += hash << 15;

    // zero-fill right shift to ensure unsigned
    return (hash >>> 0) % 0xFFFFFFFF;
}

// converts an array of 32 bit integers into a quadruple-sized 8-bit 
//   integer array containing all the bytes of the inputted array
export function toByteArray(array: number[]): number[] {
    const byteArr: number[] = [];

    for (const num of array) {
        byteArr.push((num >>> 24) & 0xFF);
        byteArr.push((num >>> 16) & 0xFF);
        byteArr.push((num >>> 8) & 0xFF);
        byteArr.push((num >>> 0) & 0xFF);
    }

    return byteArr;
}

// converts an array of 8-bit integers back into a quarter-sized
//   32-bit integer array from the array of bytes
export function fromByteArray(array: number[]): number[] {
    const outputArr: number[] = [];

    for (let i = 0; i < array.length; i += 4) {
        let num = 0;
        num |= ((array[i + 0] & 0xFF) << 24);
        num |= ((array[i + 1] & 0xFF) << 16);
        num |= ((array[i + 2] & 0xFF) << 8);
        num |= ((array[i + 3] & 0xFF) << 0);

        outputArr.push(num);
    }

    return outputArr;
}

export function toARGB8Color(hexCode: string): number {
    // input should be in RGBA format "#FF0e0FFF"

    // bits are in format AARRGGBB
    const hexStripped = hexCode.replace("#", "").replace("0x", "");
    const hexConverted = Number(`0x${hexStripped}`);

    let color = 0;
    color |= (hexConverted >>> (16 + 6) & 0b11) << 4;   // red
    color |= (hexConverted >>> (8 + 6) & 0b11) << 2;    // green
    color |= (hexConverted >>> (0 + 6) & 0b11) << 0;    // blue

    // handling alpha
    if (hexStripped.length === 8) {
        color |= (hexConverted >>> (24 + 6) & 0b11) << 6;
    } else {
        color |= 0b11000000;
    }

    return color;
}

export function calcByteLen(str: string): number {
    let len = 0;
    Array.from(str).forEach(c => len += c.charCodeAt(0) > 255 ? 4 : 1);
    return len;
}

export function cleanString(str: string, maxBytes: number): string {
    if (!str) {
        return "";
    }

    str = str.trim();

    let retStr = "";
    let numBytes = 0;

    Array.from(str).forEach(c => {
        numBytes += calcByteLen(c);

        if (numBytes <= maxBytes) {
            retStr += c;
        }
    });

    return retStr.trim();
}

interface RouteDescription {
    url: string;
    method: "GET" | "POST" | "PATCH" | "DELETE";
    body?: any;
    auth?: {
        headerName: string;
        token: string;
    };
}

async function fetchGeneric(
    routeDesc: RouteDescription,
    responseType: XMLHttpRequestResponseType,
    contentType?: string
): Promise<XMLHttpRequest> {
    const xhr = await new Promise((resolve: (xhr: XMLHttpRequest) => void, reject) => {
        const xhr = new XMLHttpRequest();

        xhr.onload = () => {
            if (xhr.status >= 200 && xhr.status < 300) {
                resolve(xhr);
            } else {
                reject(new Error(`Request failed with status ${xhr.status}!`));
            }
        };
        xhr.onerror = () => reject(new Error("Network error!"));
        xhr.ontimeout = () => reject(new Error("Fetch timeout!"));

        xhr.open(routeDesc.method, routeDesc.url, true);
        if (routeDesc.auth) {
            // xhr.setRequestHeader("Authorization", token);
            const { headerName, token } = routeDesc.auth;
            xhr.setRequestHeader(headerName, token);
        }
        if (contentType) {
            xhr.setRequestHeader("Content-Type", contentType);
        }
        xhr.responseType = responseType;

        xhr.send(routeDesc.body ? JSON.stringify(routeDesc.body) : null);
    });

    return xhr;
}

export async function fetch<T = any>(routeDesc: RouteDescription): Promise<{ status: number, jsonData?: T }> {
    const xhr = await fetchGeneric(routeDesc, "text", "application/json");
    return {
        status: xhr.status,
        jsonData: (xhr.status === 200)
            ? JSON.parse(xhr.responseText)
            : undefined,
    }
}

export async function fetchBlob(routeDesc: RouteDescription): Promise<{ status: number, data?: Uint8Array }> {
    const xhr = await fetchGeneric(routeDesc, "arraybuffer", "application/octet-stream");
    return {
        status: xhr.status,
        data: (xhr.status === 200)
            ? xhr.response
            : undefined,
    }
}

export interface ImageDesc {
    rgbData: Uint8Array;
    width: number;
    height: number;
};

export async function fetchImageCanvas(url: string): Promise<ImageDesc> {
    // only works on android phones for now 
    //   canvas and broader browser API only
    //   works in the android pebble app JS env
    //   
    // plz see:
    // https://developer.repebble.com/guides/communication/using-pebblekit-js/#differences-in-the-pebble-mobile-app
    if (!Image || !OffscreenCanvas) {
        return { width: 0, height: 0, rgbData: new Uint8Array(0) };
    }

    const img = new Image();
    img.src = url;
    return new Promise((resolve, reject) => {
        img.addEventListener("load", () => {
            const { width, height } = img;

            const canvas = new OffscreenCanvas(width, height);
            const ctx = canvas.getContext("2d");
            if (!ctx) {
                reject(new Error(`Failed to load image at url: '${url}'`));
                return;
            }

            ctx.drawImage(img, 0, 0);
            const imageData = ctx.getImageData(0, 0, width, height, { pixelFormat: "rgba-unorm8" });

            const rgbData: Uint8Array = new Uint8Array(imageData.data.length / 4 * 3);
            let p = 0;
            for (let i = 0; i < imageData.data.length; i += 4) {
                const a = imageData.data[i + 3] / 255;
                rgbData[p++] = Math.floor(imageData.data[i + 0] * a);
                rgbData[p++] = Math.floor(imageData.data[i + 1] * a);
                rgbData[p++] = Math.floor(imageData.data[i + 2] * a);
            }

            const desc: ImageDesc = { width, height, rgbData };
            resolve(desc);
        });
    });
}

export const PFP_COMPRESSED_SIZE = 48;
export const PFP_PALETTE_SIZE = 16;
export const PFP_INDEX_COUNT_PER_BIT = 2;
const DITHER_STRENGTH_DEFAULT = 0.3;

export interface DitherAlgo {
    matrix: number[];
    size: number;
    strength: number;
}
export const BAYER_DITHER_2X2 = {
    matrix: [
        0, 2,
        3, 1
    ],
    size: 2,
    strength: DITHER_STRENGTH_DEFAULT,
};
export const BAYER_DITHER_4X4 = {
    matrix: [
        0, 8, 2, 10,
        12, 4, 14, 6,
        3, 11, 1, 9,
        15, 7, 13, 5,
    ],
    size: 4,
    strength: DITHER_STRENGTH_DEFAULT,
};
export const BAYER_DITHER_8X8 = {
    matrix: [
        0, 32, 8, 40, 2, 34, 10, 42,
        48, 16, 56, 24, 50, 18, 58, 26,
        12, 44, 4, 36, 14, 46, 6, 38,
        60, 28, 52, 20, 62, 30, 54, 22,
        3, 35, 11, 43, 1, 33, 9, 41,
        51, 19, 59, 27, 49, 17, 57, 25,
        15, 47, 7, 39, 13, 45, 5, 37,
        63, 31, 55, 23, 61, 29, 53, 21,
    ],
    size: 8,
    strength: DITHER_STRENGTH_DEFAULT,
};

interface RGBColor {
    r: number;
    g: number;
    b: number;
};

function applyDither(x: number, y: number, color: RGBColor, dither: DitherAlgo) {
    const xBayerIdx = x % dither.size;
    const yBayerIdx = y % dither.size;

    let ditherOffset = dither.matrix[yBayerIdx * dither.size + xBayerIdx];
    ditherOffset /= (dither.size * dither.size);
    ditherOffset -= 0.5;
    ditherOffset *= dither.strength;

    return {
        r: color.r + Math.floor(ditherOffset * 0XFF),
        g: color.g + Math.floor(ditherOffset * 0XFF),
        b: color.b + Math.floor(ditherOffset * 0XFF),
    };
}

// converts 32 bit colors to 8 bit colors, always full alpha
function quantizeColor(color: RGBColor) {
    // 0-255 --> 0-3
    const eightToTwoBit = (eightBit: number) => Math.floor(eightBit * 4 / 256);

    let argb = 0b11000000;
    argb |= eightToTwoBit(color.r) << 4;
    argb |= eightToTwoBit(color.g) << 2;
    argb |= eightToTwoBit(color.b) << 0;

    return argb;
}

const TWO_TO_EIGHT_BIT = [
    0x00, // 0b00
    0x55, // 0b01
    0xAA, // 0b10
    0xFF, // 0b11
];

function getClosestColorIndex(palette: Uint8Array, color: RGBColor) {
    const calcDSqr = (color: RGBColor, desiredColorArgb: number) => {
        const desiredR = TWO_TO_EIGHT_BIT[(desiredColorArgb >> 4) & 0b11];
        const desiredG = TWO_TO_EIGHT_BIT[(desiredColorArgb >> 2) & 0b11];
        const desiredB = TWO_TO_EIGHT_BIT[(desiredColorArgb >> 0) & 0b11];

        const deltaR = desiredR - color.r;
        const deltaG = desiredG - color.g;
        const deltaB = desiredB - color.b;

        return (deltaR * deltaR) + (deltaG * deltaG) + (deltaB * deltaB);
    }

    let idx = 0;
    let closestDSqr = 1000000000000000;

    for (let i = 0; i < palette.length; i++) {
        const dSqr = calcDSqr(color, palette[i]);

        const closer = dSqr < closestDSqr;

        // branchless saving of indices/dsqr's
        idx = (idx * Number(!closer)) + (i * Number(closer));
        closestDSqr = (closestDSqr * Number(!closer)) + (dSqr * Number(closer));
    }

    return idx;
}

export interface CompressedImageData {
    indices: Uint8Array;
    palette: Uint8Array;
}

export function compressImageData(image: ImageDesc, dither?: DitherAlgo): CompressedImageData {
    const getPx = (x: number, y: number) => {
        const i = (y * image.width + x) * 3;
        return {
            r: image.rgbData[i + 0],
            g: image.rgbData[i + 1],
            b: image.rgbData[i + 2],
        };
    };

    type ForEachPixelCallback = (x: number, y: number, i: number, color: RGBColor) => void;
    const forEachPixel = (callback: ForEachPixelCallback) => {
        let i = 0;
        for (let y = 0; y < PFP_COMPRESSED_SIZE; y++) {
            for (let x = 0; x < PFP_COMPRESSED_SIZE; x++) {
                const xPercent = x / PFP_COMPRESSED_SIZE;
                const yPercent = y / PFP_COMPRESSED_SIZE;
                const color = getPx(
                    Math.floor(image.width * xPercent),
                    Math.floor(image.height * yPercent)
                );

                callback(x, y, i++, color);
            }
        }
    };

    // iterate to calculate palette
    const colorFreq: Record<number, number> = {};
    forEachPixel((x, y, i, color) => {
        const argb = quantizeColor(color);
        // store the frequency of the appearance of that color
        colorFreq[argb] ||= 0;
        colorFreq[argb]++;
    });
    const colorFreqArr: { argb: number, freq: number }[] = [];
    for (const [numStr, freq] of Object.entries(colorFreq)) {
        // convert frequencies to an array
        colorFreqArr.push({ argb: Number(numStr), freq });
    }
    // sort array by most frequent to convert to the most frequently used colors
    colorFreqArr.sort((a, b) => b.freq - a.freq);
    const palette = new Uint8Array(
        colorFreqArr.slice(0, PFP_PALETTE_SIZE - 1).map(({ argb }) => argb)
    );
    console.log(palette.join(" "));

    // then re-iterate to assign indices for palette in index array
    const indices = new Uint8Array(PFP_COMPRESSED_SIZE * PFP_COMPRESSED_SIZE / PFP_INDEX_COUNT_PER_BIT);
    forEachPixel((x, y, i, color) => {
        if (dither) {
            color = applyDither(x, y, color, dither);
        }
        const paletteIdx = getClosestColorIndex(palette, color);

        const arrIdx = Math.floor(i / PFP_INDEX_COUNT_PER_BIT);
        const shiftAmt = (i % PFP_INDEX_COUNT_PER_BIT) * (8 / PFP_INDEX_COUNT_PER_BIT);

        // save in array and continue
        indices[arrIdx] |= (paletteIdx << shiftAmt);
    });

    return { indices, palette };
}
