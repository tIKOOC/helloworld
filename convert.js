// convert-ppn.js
const fs = require("fs");

const inputPath = "C:/Users/ASUS/Downloads/helllo/hey-viso_en_wasm_v3_0_0.ppn";
const outputPath = "C:/Users/ASUS/Downloads/hey-viso.txt";

const b64 = fs.readFileSync(inputPath).toString("base64");
fs.writeFileSync(outputPath, b64);

console.log("✅ Base64 written to hey-viso.txt");
