import os, time, hmac, hashlib, json
from http.server import BaseHTTPRequestHandler
class handler(BaseHTTPRequestHandler):
    def do_GET(self):
        cookie = next((x.strip().split("=",1)[1] for x in self.headers.get("Cookie","").split(";") if x.strip().startswith("fm_session=")), "")
        ok = False
        try:
            issued, sig = cookie.split(".",1)
            age = int(time.time()*1000)-int(issued)
            expected = hmac.new(os.environ.get("FM_SESSION_SECRET","").encode(), issued.encode(), hashlib.sha256).hexdigest()
            ok = bool(os.environ.get("FM_SESSION_SECRET")) and 0 <= age <= 7*24*60*60*1000 and hmac.compare_digest(sig, expected)
        except Exception: pass
        if not ok:
            self.send_response(401); self.send_header("Content-Type","application/json"); self.end_headers(); self.wfile.write(b'{"error":"Unauthorized"}'); return
        query = self.path.split("?",1)[0]
        payload = {"runtime":"python","status":"ready","service":"file-metadata","features":["sha256","text-preview"],"note":"Python function is running"}
        raw = json.dumps(payload).encode()
        self.send_response(200); self.send_header("Content-Type","application/json"); self.send_header("Cache-Control","no-store"); self.end_headers(); self.wfile.write(raw)
