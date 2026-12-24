import {ascii, check, view} from './pso.js'
import {isPSIN} from './convert.js'

export const slots = Array.from({length:15}, (_,i) => 'SGTA500'+String(i).padStart(2,'0'))
const prefix = /^\((?:Автосохранение|Autosave|Autosalvataggio|Autozapis|Auto-Speichern|Automatisch speichern|Sauvegarde automatique|Guardado automático|Salvamento automático|自動セーブ|자동 저장|自动保存|自動儲存)\)\s*/iu
const suffix = / - (\d\d)\/(\d\d)\/(\d\d) ([01]\d|2[0-3]):([0-5]\d):([0-5]\d)$/

export function validTitle(title) {
  if (title.length > 127 || /[\u0000-\u001f\u007f]/.test(title)) return false
  const m = suffix.exec(title)
  if (!m || !title.slice(0,m.index).trim()) return false
  const month = Number(m[1]), day = Number(m[2])
  return month >= 1 && month <= 12 && day >= 1 && day <= new Date(Date.UTC(2000+Number(m[3]),month,0)).getUTCDate()
}

export function metadata(bytes, name = '') {
  if (isPSIN(bytes)) return {plain:true, title:'', manual:'', date:'', progress:'', auto:null}
  check(bytes.length > 264 && (bytes.length-264)%16 === 0, 'PC size')
  const title = new TextDecoder('utf-16le').decode(bytes.subarray(4,260)).split('\0')[0].trim()
  return {
    title, manual:title.replace(prefix,''), plain:false,
    auto:prefix.test(title) || /^SGTA50015(?:\.bak)?$/i.test(name),
    date:suffix.exec(title)?.[0].slice(3) ?? '',
    progress:title.match(/\d+(?:[.,]\d+)?%/)?.[0] ?? ''
  }
}

export function makeHeader(slot, title) {
  check(slots.includes(slot), 'Invalid slot')
  check(validTitle(title), 'Invalid title')
  const bytes = new Uint8Array(328), d = view(bytes)
  d.setUint32(0, 1)
  d.setUint32(4, 1)
  for (let i=0; i<title.length; i++) d.setUint16(8+i*2, title.charCodeAt(i))
  bytes.set(ascii(slot), 0x108)
  bytes[0x134] = 0x1b
  d.setUint32(0x140, 0x545408a7)
  bytes[0x144] = 0x7b
  return bytes
}

const table = Uint32Array.from({length:256}, (_,i) => {
  for (let j=0; j<8; j++) i = (i >>> 1) ^ ((i & 1) ? 0xedb88320 : 0)
  return i
})

export function crc32(bytes) {
  let crc = -1
  for (const b of bytes) crc = (crc >>> 8) ^ table[(crc ^ b) & 255]
  return ~crc >>> 0
}

// Stored ZIP32. Paths are ASCII and determined entirely by the selected slot.
export function makeZip(slot, save, header, thumbnail) {
  check(slots.includes(slot), 'Invalid slot')
  const dir = '00000001/'+slot+'/'
  const files = [[dir+slot, save], ['Headers/00000001/'+slot+'.header', header]]
  if (thumbnail) {
    check([137,80,78,71,13,10,26,10].every((v,i) => thumbnail[i] === v), 'Invalid PNG')
    files.push([dir+'__thumbnail.png',thumbnail])
  }
  const directory = files.reduce((n,[name,data]) => n+30+name.length+data.length,0)
  const size = files.reduce((n,[name]) => n+46+name.length,0)
  check(directory+size+22 < 0xffffffff, 'ZIP overflow')
  const bytes = new Uint8Array(directory+size+22), d = view(bytes)
  const u16 = (i,n) => d.setUint16(i,n,true)
  const u32 = (i,n) => d.setUint32(i,n,true)
  let local = 0, central = directory
  for (const [name,data] of files) {
    const path = ascii(name)
    u32(local,0x04034b50)
    u16(local+4,20)
    u16(local+12,33) // DOS date 1980-01-01
    u32(local+14,crc32(data))
    u32(local+18,data.length)
    u32(local+22,data.length)
    u16(local+26,path.length)
    bytes.set(path,local+30)
    bytes.set(data,local+30+path.length)
    u32(central,0x02014b50)
    u16(central+4,20)
    bytes.set(bytes.subarray(local+4,local+30),central+6)
    u32(central+42,local)
    bytes.set(path,central+46)
    local += 30+path.length+data.length
    central += 46+path.length
  }
  u32(central,0x06054b50)
  u16(central+8,files.length)
  u16(central+10,files.length)
  u32(central+12,size)
  u32(central+16,directory)
  return bytes
}
