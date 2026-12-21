// The romdev server and this client need access to the same checkout.
import {resolve} from 'node:path';
import {fileURLToPath} from 'node:url';
import {statSync} from 'node:fs';
import {romdev} from '../tests/lib/romdev.mjs';

const game = process.argv[2] || 'jetski';
if (!/^[a-z][a-z0-9_-]*$/.test(game)) throw Error('Expected a game directory name');
const path = fileURLToPath(new URL('../games/'+game+'/',import.meta.url));
const outputPath = resolve(path,game+'.elf');
if(game==='jetski'){ await import('./horizons.mjs'); await import('./banks.mjs'); }
const rd = romdev({session:'psp-build-'+game});
try {
  const result = await rd.tool('build',{platform:'psp',path,output:'rom',outputPath});
  if (!result.ok || !result.binaryBytes || statSync(outputPath).size !== result.binaryBytes)
    throw Error(result.log || JSON.stringify(result).slice(0,500));
  console.log(outputPath,result.binaryBytes,'bytes');
} catch (error) {
  console.error(error);
  await rd.bye(1);
}
await rd.bye(0);
