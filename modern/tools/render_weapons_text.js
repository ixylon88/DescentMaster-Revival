#!/usr/bin/env node
"use strict";

// Produce a DOS/Windows 9x-readable reference from the one authoritative
// WEAPONS.md. ASCII, LF in Git; the packaging script writes CRLF copies.
// Tables are expanded into labeled records, never truncated to 78 columns.
const fs = require("node:fs");
const path = require("node:path");

function renderWeaponsText(markdown,limit=78){
 if(!markdown.startsWith("# WEAPONS")||/[^\x00-\x7F]/.test(markdown))throw Error("Expected ASCII WEAPONS.md");
 const out=[],refs=[],refIds=new Map(),src=markdown.replace(/\r\n?/g,"\n").split("\n");
 const blank=()=>{if(out.length && out[out.length-1]!=="")out.push("")};
 function inline(input){
  let s=input.trim();
  s=s.replace(/\[([^\]]+)\]\((https?:\/\/[^)]+)\)/g,(whole,label,url)=>{
   if(!refIds.has(url)){refIds.set(url,refs.length+1);refs.push({label,url})}
   return `${label} [${refIds.get(url)}]`;
  });
  s=s.replace(/`([^`]+)`/g,"$1").replace(/\*\*([^*]+)\*\*/g,"*$1*");
  return s.replace(/\\([|*_])/g,"$1");
 }
 function wrap(text,first="",more=first){
  const words=inline(text).split(/\s+/).filter(Boolean);
  let line=first, prefix=first;
  function emit(){if(line.trim())out.push(line.replace(/\s+$/,""));line=more;prefix=more}
  for(let word of words){
   for(;;){
    const spacer=line.length>prefix.length?" ":"";
    if(line.length+spacer.length+word.length<=limit){line+=spacer+word;break}
    if(line.length>prefix.length){emit();continue}
    const room=limit-line.length;
    if(room<1)throw Error("Continuation indent too wide");
    line+=word.slice(0,room);word=word.slice(room);emit();
    if(!word)break;
   }
  }
  if(line.trim())out.push(line.replace(/\s+$/,""));
 }
 function cells(line){
  const xs=[];let buf="",escaped=false;
  for(let i=0;i<line.length;i++){
   const ch=line[i];
   if(escaped){buf+=ch;escaped=false;continue}
   if(ch==="\\"){escaped=true;continue}
   if(ch==="|"){xs.push(buf.trim());buf="";continue}
   buf+=ch;
  }
  if(buf.trim())xs.push(buf.trim());
  if(line.trim().startsWith("|"))xs.shift();
  return xs;
 }
 const sep=line=>/^\|\s*:?-{2,}:?\s*\|/.test(line);
 let i=0,tableCount=0,entryCount=0;
 while(i<src.length){
  const line=src[i].trimEnd(),trimmed=line.trim();
  if(!trimmed){blank();i++;continue}
  if(trimmed==="<!-- BEGIN D1 HISTORICAL WEAPON COMPARISON -->"||
     trimmed==="<!-- END D1 HISTORICAL WEAPON COMPARISON -->"){i++;continue}
  if(trimmed==="$$"){
   const tex=[];i++;
   while(i<src.length&&src[i].trim()!=="$$"){tex.push(src[i]);i++}
   if(i===src.length)throw Error("Unclosed math block");
   const formula=tex.join(" ");
   if(formula.includes("begin{cases}")&&formula.includes("Rohwert")){
    blank();out.push("  D2 LASER-LEVEL MAPPING:");
    out.push("    Raw values 0..3: projectile ID = raw value");
    out.push("    Raw values 4+ : projectile ID = raw value + 26");blank();
   }else{
    throw Error("Unsupported Markdown formula; update converter explicitly");
   }
   i++;continue;
  }
  if(trimmed.startsWith("|")&&i+1<src.length&&sep(src[i+1].trim())){
   const headers=cells(trimmed),dividers=cells(src[i+1].trim());
   if(headers.length!==dividers.length||!headers.length)throw Error("Bad Markdown table header");
   tableCount++;blank();out.push("  TABLE "+tableCount);out.push("  "+("-".repeat(70)));i+=2;let entry=0;
   while(i<src.length&&src[i].trim().startsWith("|")){
    const values=cells(src[i].trim());
    if(values.length!==headers.length)throw Error(`Table ${tableCount} row ${entry+1}: ${values.length} vs ${headers.length}`);
    entry++;entryCount++;out.push(`  Entry ${String(entry).padStart(3,"0")}`);
    for(let col=0;col<headers.length;col++)wrap(`${headers[col]}: ${values[col]}`,"    ","      ");
    out.push("");i++;
   }
   blank();continue;
  }
  const heading=trimmed.match(/^(#{1,6})\s+(.*)$/);
  if(heading){
   blank();const h=inline(heading[2]);wrap(heading[1].length===1?h.toUpperCase():h);
   out.push((heading[1].length<=2?"=":"-").repeat(Math.min(limit,h.length)));blank();i++;continue;
  }
  if(/^[-*]\s+/.test(trimmed)){
   wrap(trimmed.slice(2),"  - ","    ");i++;continue;
  }
  if(/^\d+\.\s+/.test(trimmed)){
   const m=trimmed.match(/^(\d+\.)\s+(.*)$/);wrap(m[2],"  "+m[1]+" ","      ");i++;continue;
  }
  if(trimmed==="---"){blank();out.push("-".repeat(limit));blank();i++;continue}
  if(trimmed.startsWith("```")){throw Error("Code blocks require explicit rendering support")}
  wrap(trimmed);i++;
 }
 if(refs.length){
  blank();out.push("LINKS AND SOURCE REFERENCES");out.push("===========================");
  for(let j=0;j<refs.length;j++){
   wrap(`[${j+1}] ${refs[j].label}`,"  ","    ");
   wrap(refs[j].url,"    ","    ");
  }
 }
 while(out.length&&out[out.length-1]==="")out.pop();
 const txt=out.join("\n")+"\n";
 if(txt.split("\n").some(line=>line.length>limit))throw Error("Output contains overwidth lines");
 if(entryCount<150||tableCount<8)throw Error(`Incomplete weapon reference: ${entryCount} records in ${tableCount} tables`);
 return {text:txt,tableCount,entryCount,linkCount:refs.length};
}

if (require.main === module) {
  const root = path.resolve(__dirname, "..");
  const input = fs.readFileSync(path.join(root,"WEAPONS.md"),"ascii");
  const output = renderWeaponsText(input,78);
  const target = path.join(root,"WEAPONS.txt");
  if (process.argv.includes("--check")) {
    const actual = fs.readFileSync(target,"ascii");
    if (actual !== output.text) {
      process.stderr.write("WEAPONS.txt is stale. Run node modern/tools/render_weapons_text.js\n");
      process.exitCode = 1;
    } else {
      process.stdout.write("PASS: WEAPONS.txt matches Markdown exactly\n");
    }
  } else {
    fs.writeFileSync(target,output.text,"ascii");
    process.stdout.write("Generated WEAPONS.txt ("+output.entryCount+" entries, "
      +output.tableCount+" tables, max 78 columns)\n");
  }
}
module.exports = {renderWeaponsText};
