import createModule from './imagelab.js';
const Module = await createModule();

const canvas = document.getElementById('c');
const ctx = canvas.getContext('2d');
const imgEl = document.getElementById('img');

const grayscale = Module.cwrap('grayscale', null, ['number','number','number']);
const box_blur  = Module.cwrap('box_blur',  null, ['number','number','number']);
const sobel     = Module.cwrap('sobel',     null, ['number','number','number']);

function drawTestPattern() {
  canvas.width = 512; canvas.height = 256;
  // gradient
  const g = ctx.createLinearGradient(0,0,canvas.width,0);
  g.addColorStop(0,'red'); g.addColorStop(0.5,'green'); g.addColorStop(1,'blue');
  ctx.fillStyle = g; ctx.fillRect(0,0,canvas.width,canvas.height);
  // checker overlay
  for (let y=0; y<canvas.height; y+=32) {
    for (let x=0; x<canvas.width; x+=32) {
      if (((x+y)/32)&1) { ctx.fillStyle='rgba(255,255,255,0.2)'; ctx.fillRect(x,y,32,32); }
    }
  }
}

imgEl.onload = () => {
  canvas.width = imgEl.naturalWidth;
  canvas.height = imgEl.naturalHeight;
  ctx.drawImage(imgEl, 0, 0);
};

document.getElementById('file').onchange = (e) => {
  const file = e.target.files?.[0]; if (!file) return;
  const img = new Image();
  img.onload = () => { canvas.width=img.naturalWidth; canvas.height=img.naturalHeight; ctx.drawImage(img,0,0); };
  img.crossOrigin = 'anonymous';
  img.src = URL.createObjectURL(file);
};

function withPixels(run) {
  try {
    const imageData = ctx.getImageData(0, 0, canvas.width, canvas.height);
    const bytes = imageData.data;
    const p = Module._malloc(bytes.length);
    Module.HEAPU8.set(bytes, p);
    run(p, canvas.width, canvas.height);
    bytes.set(Module.HEAPU8.subarray(p, p + bytes.length));
    Module._free(p);
    ctx.putImageData(imageData, 0, 0);
  } catch (e) {
    console.error(e);
    alert('Could not read pixels. If you loaded a remote image, CORS may be blocking getImageData(). Try the file picker or a local image.');
  }
}

document.getElementById('btn-gray').onclick  = () => withPixels(grayscale);
document.getElementById('btn-blur').onclick  = () => withPixels(box_blur);
document.getElementById('btn-sobel').onclick = () => withPixels(sobel);
document.getElementById('btn-reset').onclick = () => {
  if (imgEl.complete && imgEl.naturalWidth) ctx.drawImage(imgEl, 0, 0);
  else drawTestPattern();
};

// draw something visible immediately
if (!(imgEl.complete && imgEl.naturalWidth)) drawTestPattern();
