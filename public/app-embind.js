import createModule from './imagelab-embind.js';

const Module = await createModule();

const canvas = document.getElementById('c');
const ctx = canvas.getContext('2d');
const imgEl = document.getElementById('img');

let wasmImg; // Module.Image

imgEl.onload = () => {
  canvas.width  = imgEl.naturalWidth;
  canvas.height = imgEl.naturalHeight;
  ctx.drawImage(imgEl, 0, 0);

  // construct the C++ Image and load pixels (copies once)
  wasmImg?.delete?.();
  wasmImg = new Module.Image(canvas.width, canvas.height);
  const data = ctx.getImageData(0, 0, canvas.width, canvas.height).data;
  wasmImg.load(new Uint8Array(data.buffer));
};

function renderFromWasm() {
  const view = wasmImg.pixelsView();           // Uint8Array view of WASM memory
  const out = new ImageData(canvas.width, canvas.height);
  out.data.set(view);                           // copy to JS canvas buffer
  ctx.putImageData(out, 0, 0);
}

document.getElementById('btn-gray').onclick  = () => { wasmImg.grayscale(); renderFromWasm(); };
document.getElementById('btn-blur').onclick  = () => { wasmImg.boxBlur();   renderFromWasm(); };
document.getElementById('btn-sobel').onclick = () => { wasmImg.sobel();     renderFromWasm(); };
document.getElementById('btn-reset').onclick = () => {
  ctx.drawImage(imgEl, 0, 0);
  wasmImg.load(new Uint8Array(ctx.getImageData(0,0,canvas.width,canvas.height).data.buffer));
};
