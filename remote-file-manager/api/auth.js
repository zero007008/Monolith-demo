import { signSession, json } from "./_auth.js";
export default async function handler(req) {
  if (req.method === "GET") return json({authenticated:false});
  if (req.method !== "POST") return json({error:"Method not allowed"},405);
  let body; try { body = await req.json(); } catch { return json({error:"Invalid request"},400); }
  const password = process.env.FM_ADMIN_PASSWORD || "";
  if (!password || !process.env.FM_SESSION_SECRET) return json({error:"Authentication is not configured"},503);
  if (typeof body.password !== "string" || body.password.length > 256 || body.password !== password) return json({error:"Incorrect password"},401);
  return json({ok:true},{status:200,headers:{"set-cookie":`fm_session=${signSession()}; HttpOnly; Secure; SameSite=Strict; Path=/; Max-Age=604800`}});
}