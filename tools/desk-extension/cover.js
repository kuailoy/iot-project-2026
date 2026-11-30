// Album covers for the display's Music page. The display shows only black and
// white, so the picture is made ready here: cut square from the middle
// (video pictures are wide), scaled to COVER_SIZE and dithered (Atkinson: keeps
// more contrast than Floyd-Steinberg, which suits the small E-Ink picture).
// The display gets 1 bit per pixel, rows top to bottom, highest bit first,
// 1 = black (src/services/NowPlaying.h).

const COVER_SIZE = 200;

// Grey 0..255 per pixel from RGBA
function toGray(rgba, count) {
  const gray = new Float32Array(count);
  for (let i = 0; i < count; i++) {
    gray[i] = 0.299 * rgba[4 * i] + 0.587 * rgba[4 * i + 1] + 0.114 * rgba[4 * i + 2];
  }
  return gray;
}

// Spread the darkest 2% to black and the lightest 2% to white, so dull
// covers don't turn into one grey; nearly flat pictures are left as they are
function stretch(gray) {
  const sorted = Float32Array.from(gray).sort();
  const low = sorted[Math.floor(sorted.length * 0.02)];
  const high = sorted[Math.floor(sorted.length * 0.98)];
  if (high - low < 32) {
    return;
  }
  for (let i = 0; i < gray.length; i++) {
    gray[i] = Math.min(255, Math.max(0, ((gray[i] - low) * 255) / (high - low)));
  }
}

// Atkinson dithering of a size x size grey picture into packed bits
function dither(gray, size) {
  const bits = new Uint8Array((size * size) / 8);
  const spread = [[1, 0], [2, 0], [-1, 1], [0, 1], [1, 1], [0, 2]];
  for (let y = 0; y < size; y++) {
    for (let x = 0; x < size; x++) {
      const i = y * size + x;
      const black = gray[i] < 128;
      if (black) {
        bits[i >> 3] |= 0x80 >> (i & 7);
      }
      const error = (gray[i] - (black ? 0 : 255)) / 8;
      for (const [dx, dy] of spread) {
        const nx = x + dx;
        const ny = y + dy;
        if (nx >= 0 && nx < size && ny < size) {
          gray[ny * size + nx] += error;
        }
      }
    }
  }
  return bits;
}

function toBase64(bytes) {
  let text = "";
  for (let i = 0; i < bytes.length; i++) {
    text += String.fromCharCode(bytes[i]);
  }
  return btoa(text);
}

// The cover at `url` as the display's base64 bits
async function coverBits(url) {
  const answer = await fetch(url, { signal: AbortSignal.timeout(8000) });
  if (!answer.ok) {
    throw new Error(`cover answered ${answer.status}`);
  }
  const image = await createImageBitmap(await answer.blob());
  const side = Math.min(image.width, image.height);
  const canvas = new OffscreenCanvas(COVER_SIZE, COVER_SIZE);
  const context = canvas.getContext("2d");
  context.fillStyle = "#fff";  // Transparent parts count as white
  context.fillRect(0, 0, COVER_SIZE, COVER_SIZE);
  context.drawImage(image, (image.width - side) / 2, (image.height - side) / 2, side, side, 0, 0, COVER_SIZE, COVER_SIZE);
  const rgba = context.getImageData(0, 0, COVER_SIZE, COVER_SIZE).data;
  const gray = toGray(rgba, COVER_SIZE * COVER_SIZE);
  stretch(gray);
  return toBase64(dither(gray, COVER_SIZE));
}
