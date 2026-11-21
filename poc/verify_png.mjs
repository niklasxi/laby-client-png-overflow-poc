import fs from 'node:fs';
import path from 'node:path';
import { createInflate, crc32 } from 'node:zlib';

const filename = path.resolve(process.argv[2] ?? 'poc/fixture.png');
const fd = fs.openSync(filename, 'r');
const fileSize = fs.fstatSync(fd).size;

function readExactly(length, position) {
  const buffer = Buffer.alloc(length);
  if (fs.readSync(fd, buffer, 0, length, position) !== length) {
    throw new Error(`Truncated PNG at offset ${position}`);
  }
  return buffer;
}

let compressedStart;
let compressedLength;
let width;
let height;
let bitDepth;
let colorType;
const types = [];

try {
  if (readExactly(8, 0).toString('hex') !== '89504e470d0a1a0a') {
    throw new Error('Invalid PNG signature');
  }

  let offset = 8;
  while (offset < fileSize) {
    const chunkHeader = readExactly(8, offset);
    const length = chunkHeader.readUInt32BE(0);
    const type = chunkHeader.toString('ascii', 4, 8);
    if (offset + 12 + length > fileSize) throw new Error(`Truncated ${type} chunk`);
    const payload = readExactly(length, offset + 8);
    const storedCrc = readExactly(4, offset + 8 + length).readUInt32BE(0);
    const computedCrc = crc32(payload, crc32(Buffer.from(type, 'ascii')));
    if (storedCrc !== computedCrc) throw new Error(`Invalid ${type} CRC`);
    types.push(type);

    if (type === 'IHDR') {
      if (length !== 13) throw new Error('Invalid IHDR length');
      width = payload.readUInt32BE(0);
      height = payload.readUInt32BE(4);
      bitDepth = payload[8];
      colorType = payload[9];
      if (payload.subarray(10).some((value) => value !== 0)) {
        throw new Error('Unexpected PNG compression, filter, or interlace mode');
      }
    }
    if (type === 'IDAT') {
      compressedStart = offset + 8;
      compressedLength = length;
    }
    offset += 12 + length;
  }
  if (types.join(',') !== 'IHDR,IDAT,IEND') throw new Error(`Unexpected chunks: ${types}`);
  if (width !== 23171 || height !== 23171 || bitDepth !== 16 || colorType !== 0) {
    throw new Error('Unexpected image metadata');
  }
} finally {
  fs.closeSync(fd);
}

const rowBytes = width * 2 + 1;
const expectedBytes = height * rowBytes;
let inflatedBytes = 0;
let invalidByte = false;
const compressed = fs.createReadStream(filename, {
  start: compressedStart,
  end: compressedStart + compressedLength - 1,
});
for await (const data of compressed.pipe(createInflate())) {
  if (!invalidByte && data.some((value) => value !== 0)) invalidByte = true;
  inflatedBytes += data.length;
}
if (invalidByte) throw new Error('Expected all-zero scanlines');
if (inflatedBytes !== expectedBytes) {
  throw new Error(`Inflated ${inflatedBytes} bytes; expected ${expectedBytes}`);
}

console.log(`Valid PNG: ${width} x ${height}, ${bitDepth}-bit grayscale`);
console.log(`Chunks: ${types.join(', ')}`);
console.log(`Inflated scanline bytes: ${inflatedBytes.toLocaleString()}`);
