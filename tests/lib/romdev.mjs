// Shared HTTP client for PSP builds and PPSSPP input and frame checks.
import { ROMDEV_URL } from './romdev-url.mjs';

/**
 * @param {{session: string, agent?: string, timeoutMs?: number}} opts
 */
export function romdev({ session, agent = session, timeoutMs = 600000 }) {
  const headers = { 'Content-Type': 'application/json', 'x-romdev-session': session, 'x-romdev-agent': agent };
  const bye = async (code) => {
    try { await fetch(`${ROMDEV_URL}/tool/host`, { method: 'POST', headers, body: '{"op":"shutdown"}', signal: AbortSignal.timeout(30000) }); } catch { /* the run ends either way */ }
    process.exit(code);
  };
  const tool = async (name, args) => {
    const r = await fetch(`${ROMDEV_URL}/tool/${name}`, { method: 'POST', headers, body: JSON.stringify(args), signal: AbortSignal.timeout(timeoutMs) });
    const t = await r.text();
    let j; try { j = JSON.parse(t); } catch { j = t; }
    if (!r.ok || j?.error) { console.error(`romdev ${name}: ${t.slice(0, 600)}`); await bye(3); }
    return j;
  };
  return {
    tool, bye,
    set: pad => tool('input', {op:'set',ports:[pad,{}]}),
    shot: (path,frames=1) => tool('frame', {op:'stepAndShot',frames,path}),
  };
}
