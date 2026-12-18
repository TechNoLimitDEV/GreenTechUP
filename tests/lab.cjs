const assert=require("node:assert/strict");
let next, params, count=0, size, sampler;
const elements={generation:{value:'native',options:[]},scaling:{value:'native',options:[]}};
const document={getElementById:id=>elements[id]??={style:{},clientWidth:800,clientHeight:600,getContext:()=>({configure(){},getCurrentTexture:()=>texture})},querySelector:id=>elements[id.slice(1)]??={}};
const texture={destroy(){},createView(){}};
const window={isSecureContext:true};
const GPUBufferUsage={}, GPUTextureUsage={};
const pipeline={getBindGroupLayout(){}};
const device={lost:new Promise(()=>{}),addEventListener(){},createShaderModule(){},createRenderPipeline:()=>pipeline,createRenderPipelineAsync:async()=>pipeline,createBuffer(){},createBindGroup(){},createTexture:o=>{size=o.size;return texture}, createSampler:o=>{sampler=o.magFilter},createCommandEncoder:()=>({beginRenderPass:()=>({setPipeline(){},setBindGroup(){},draw(){count++},end(){}}),finish(){}}),queue:{writeBuffer:(b,o,v)=>params=v,submit(){}}};
Object.defineProperty(globalThis,'navigator',{value:{gpu:{requestAdapter:async()=>({requestDevice:async()=>device}),getPreferredCanvasFormat(){}}}});
function requestAnimationFrame(f){next=f}
// Run the actual lab script with a fake device. No shader compilation here.
const html = require("node:fs").readFileSync("launcher/webgpu/index.html", "utf8");
eval(html.split("<script>")[1].split("</script>")[0]);
setImmediate(()=>{
let t=0;
for(const g of ['native','blend','motion']) for(const s of ['native','linear','nearest']){
elements.generation.value=g;elements.scaling.value=s;elements.scaling.onchange();
count=0;next(t+=16);next(t+=16);
assert.deepEqual(size,s==='native'?[800,600]:[400,300]);
assert.equal(sampler,s==='linear'?'linear':'nearest');
assert.equal(params[2],g==='native'?1:0.5);
assert.equal(params[3]>0,g==='motion');
next(t+=16);assert.equal(count,g==='native'?6:5);assert.equal(params[2],1);
}
console.log('9 combinations passed');
})
