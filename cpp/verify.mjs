// A comparison harness only. The reader receives no expected registry outputs.
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {readFileSync, writeFileSync, mkdtempSync, rmSync, truncateSync} from 'node:fs';
import {join, resolve, dirname} from 'node:path';
import {fileURLToPath} from 'node:url';
const here = dirname(fileURLToPath(import.meta.url));
const evidence = resolve(process.argv[2] ?? join(here,'../vectors'));
const run = (exe, args) => spawnSync(exe, args, {encoding: 'utf8', timeout: 30000});
const replay = run('sh', [join(here,'replay.sh'), evidence]);
assert.equal(replay.status, 0, replay.stderr);
const actual = replay.stdout.trim().split('\n').map(s => JSON.parse(s));
assert.equal(actual.length, 7);
assert.equal(new Set(actual.map(r => r.id)).size, 7);
// Open the oracle only after all seven cold replays completed.
const expected = JSON.parse(readFileSync(join(evidence,'vectors.json'), 'utf8'));
assert.equal(expected.cases.length, actual.length);
for (const [i,r] of actual.entries()) {
  const want = expected.cases[i];
  for (const key of ['id','height','hash','state','owner','revision','accepted','refused'])
    assert.equal(r[key], want[key], r.id+' '+key);
  assert.equal(r.anchor,expected.anchor);
  assert.equal(r.subject,expected.subject);
  assert.equal(r.network,'regtest');
  assert.equal(r.G,'445713dd3918d357b6694c00cdde2476f274fa09a66f555b1224003e12dd4fd9');
  assert.equal(r.bitcoinGenesis,'0f9188f13cb7b2c71f2a335e3a4fc328bf5beb436012afca590b1a11466e2206');
  assert.equal(r.profile,'AIP-OPEN-REGISTRY-EXP-3-CANDIDATE-2');
  assert.equal(r.freshness,'NOT_ESTABLISHED');
  assert.equal(r.finality,'NOT_ESTABLISHED');
  assert.equal(r.blocksRead, want.height);
  assert.equal(r.status,'OWNED_AT_BLOCK');
  assert.deepEqual(r.reasons,r.refused ? {TAKEN: r.refused} : {});
  console.log(r.id, r.height, r.state, 'OK');
}
assert.equal(replay.stdout,readFileSync(join(here,'results.ndjson'),'utf8'), 'saved results drift');
const [anchor,label,id,height,tip] = readFileSync(join(here,'pins.tsv'),'utf8').split('\n')[0].split('\t');
const file = join(evidence, id+'.hex');
const archive = readFileSync(file,'utf8');
const reader = join(here,'reader');
const args = [anchor,label,id,height,tip,file];
const absent = run(reader, args.with(1,'other'));
assert.equal(absent.status,0,absent.stderr);
const missing = JSON.parse(absent.stdout);
assert.equal(missing.owner,null);
assert.equal(missing.revision,null);
assert.equal(missing.status,'UNREGISTERED_AT_BLOCK');
assert.equal(missing.state,actual[0].state);
const reject = (a, description) => {
  const r = run(reader, a);
  assert.equal(r.status,1,description);
  assert.equal(r.stdout,'',description);
  assert.match(r.stderr,/^UNKNOWN: /,description);
};
reject(args.with(0, '0'.repeat(64)), 'wrong anchor');
reject(args.with(4, '0'.repeat(64)), 'wrong tip');
reject(args.with(3, '120'), 'preactivation');
reject(args.with(3, '10001'), 'height cap');
reject(args.with(1, 'MixedCase'), 'invalid label');
const tmp = mkdtempSync(join(here,'.mutations-'));
try {
  // A height and a revision alone cannot identify a holder across a fork.
  const b = readFileSync(join(evidence,'b.hex'),'utf8').trimEnd().split('\n');
  assert.deepEqual(b.slice(0,129),archive.trimEnd().split('\n').slice(0,129));
  const prefix = join(tmp,'b130.hex');
  writeFileSync(prefix,b.slice(0,130).join('\n')+'\n');
  const pinB = '41d76d344cb79ed2fe9767f8520cc5bd34498fde2c3ec82ae8ffa1777091bb65';
  const br = run(reader,[anchor,label,'b130','130',pinB,prefix]);
  assert.equal(br.status,0,br.stderr);
  const b130 = JSON.parse(br.stdout);
  for (const key of ['subject','height','profile','revision','G','anchor','status'])
    assert.equal(b130[key],actual[0][key]);
  assert.equal(b130.hash,pinB);
  assert.equal(b130.owner,actual[1].owner);
  assert.notEqual(b130.owner,actual[0].owner);
  assert.notEqual(b130.state,actual[0].state);
  reject(args.with(5,prefix),'crossed branch pin');
  console.log('Same-height fork 130: distinct owners at revision 0, crossed pin refused');
  const bad = join(tmp,'candidate.hex');
  const lines = archive.trimEnd().split('\n');
  const change = (line,i) => line.slice(0,i) + (line[i]==='0'?'1':'0') + line.slice(i+1);
  const first = lines[0];
  const cases = {
    'truncation': archive.slice(0,-3),
    'surplus block': archive + first + '\n',
    'missing block': lines.slice(1).join('\n'),
    'invalid hex': 'zz'+archive.slice(2),
    'broken parent': change(archive,8),
    'coinbase output': change(archive,first.indexOf('0014')+8),
    'witness reserved bytes': change(archive,first.length-10),
    'trailing block bytes': lines.with(0,first+'00').join('\n'),
    'nonminimal CompactSize': archive.slice(0,160)+'fd0100'+archive.slice(162)
  };
  for (const [description,bytes] of Object.entries(cases)) {
    writeFileSync(bad,bytes);
    reject(args.with(5,bad), description);
  }
  truncateSync(bad,128*1024*1024+1);
  reject(args.with(5,bad), 'archive cap');
  console.log('7/7 historical replays, absence lookup and', 7+Object.keys(cases).length, 'negative checks passed');
} finally {
  rmSync(tmp,{recursive:true,force:true});
}
