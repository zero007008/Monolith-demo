import { createHmac, timingSafeEqual } from "node:crypto";
const secret = process.env.FM_SESSION_SECRET || "";
export function signSession() {
  const issued = String(Date.now());
  const sig = createHmac("sha256", secret).update(issued).digest("hex");
  return issued + "." + sig;
}
export function validSession(req) {
  if (!secret) return false;
  const raw = (req.headers.get("cookie") || "").split(";").map(x=>x.trim()).find(x=>x.startsWith("fm_session="))?.slice(11);
  if (!raw) return false;
  const [issued, sig] = raw.split(".");
  if (!issued || !sig || Date.now() - Number(issued) > 7*24*60*60*1000 || Number(issued) > Date.now()+60000) return false;
  const expected = createHmac("sha256", secret).update(issued).digest("hex");
  try { return timingSafeEqual(Buffer.from(sig), Buffer.from(expected)); } catch { return false; }
}
export function json(data,status=200,headers={}) {
  return new Response(JSON.stringify(data),{status,headers:{"content-type":"application/json; charset=utf-8","cache-control":"no-store",...headers}});
}