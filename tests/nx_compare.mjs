import fs from 'node:fs'
import path from 'node:path'
import os from 'node:os'
import assert from 'node:assert/strict'
import {execFileSync} from 'node:child_process'
import {toolbox} from '../romfs/converter/toolbox.js'

const test = path.resolve(process.argv[2])
const tmp = fs.mkdtempSync(path.join(os.tmpdir(),'nx-test-'))
const template = new Uint8Array(fs.readFileSync('romfs/converter/tu27-template.psin'))
try {
  let i=0
  for(const name of fs.readdirSync('romfs/preset_saves')) {
    const folder='romfs/preset_saves/'+name
    const file=path.join(folder,fs.readdirSync(folder)[0])
    const src=new Uint8Array(fs.readFileSync(file))
    const index=[0,1,2,3,14][i++],slot='SGTA500'+String(index).padStart(2,'0')
    const meta=execFileSync(test,[file,tmp,index]).toString()
    const original=Buffer.from(src.slice(4,260)).toString('utf16le').split('\0')[0]
    assert(meta.includes(original+' | '+original.match(/\d+(?:[.,]\d+)?%/)[0]))
    const dir=path.join(tmp,slot)
    const save=fs.readFileSync(path.join(dir,'00000001',slot,slot))
    const header=fs.readFileSync(path.join(dir,'Headers','00000001',slot+'.header'))
    const title=Buffer.from(header.subarray(8,264)).swap16().toString('utf16le').split('\0')[0]
    const ref=toolbox(src,template,index,title.slice(-17))
    assert(save.equals(ref.save),'body differs')
    assert(header.equals(ref.header),'header differs')
    assert(fs.readFileSync(file).equals(src),'source modified')
    console.log(name,slot,save.length,'+ header OK')
  }
  assert.throws(()=>execFileSync(test,['README.md',tmp,5]))
  assert.throws(()=>execFileSync(test,['romfs/preset_saves/4%/SGTA50000',tmp,0]))
  assert(!fs.existsSync(path.join(tmp,'SGTA50005')))
  console.log('Invalid input and existing output rejected')
} finally {
  fs.rmSync(tmp,{recursive:true,force:true})
}
