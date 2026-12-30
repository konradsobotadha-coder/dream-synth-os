#!/usr/bin/env python3
"""Local-only Dream Synth preset mailbox. No firmware upload or general MIDI API."""
import json, os, re, secrets, time, threading
from pathlib import Path
from http.server import SimpleHTTPRequestHandler

ID=re.compile(r"(?:[0-9a-f]{32}|[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12})\Z")
MAX=16384
TTL=45
class Mailbox:
    def __init__(self, base=None):
        self.base=Path(base or Path.home()/".dream-synth-os"/"bridge-v1")
        self.base.mkdir(mode=0o700,parents=True,exist_ok=True)
        for part in ("requests","inflight","replies"):
            (self.base/part).mkdir(mode=0o700,exist_ok=True)
        self.token=secrets.token_hex(32)
        self.lock=threading.Lock()
        self.claimed={}
    @staticmethod
    def load(p):
        if p.is_symlink() or not p.is_file() or p.stat().st_size>MAX:
            raise ValueError("Invalid mailbox file")
        with p.open("rb") as f: return json.loads(f.read(MAX+1))
    def reply(self,uid,result):
        path=self.base/"replies"/(uid+".json")
        if path.exists(): return
        data=json.dumps(dict(result,id=uid),separators=(",",":")).encode()
        if len(data)>MAX: raise ValueError("Response too large")
        tmp=path.with_name(uid+"."+secrets.token_hex(6)+".tmp")
        with tmp.open("xb") as f: f.write(data)
        os.replace(tmp,path)
    def take(self):
        with self.lock:
            now=time.time()
            for uid,stamp in list(self.claimed.items()):
                if now-stamp>TTL:
                    self.claimed.pop(uid)
                    self.reply(uid,{"ok":False,"error":"Transfer outcome unknown. Refresh device before retry."})
                    (self.base/"inflight"/(uid+".json")).unlink(missing_ok=True)
            for path in sorted((self.base/"requests").glob("*.json"))[:128]:
                uid=path.stem
                if not ID.fullmatch(uid) or path.is_symlink(): continue
                try:
                    stamp=path.stat().st_mtime
                    if now-stamp>TTL:
                        path.unlink(missing_ok=True);continue
                    target=self.base/"inflight"/path.name
                    if target.exists(): continue
                    os.replace(path,target)
                    req=self.load(target)
                    if not isinstance(req,dict) or req.get("id")!=uid or req.get("op") not in ("list","read","write"):
                        raise ValueError("Invalid request")
                    self.claimed[uid]=now
                    req["expiresAt"]=int((stamp+TTL)*1000)
                    return req
                except FileNotFoundError: continue
                except (ValueError,OSError) as exc:
                    self.reply(uid,{"ok":False,"error":"Invalid request: "+str(exc)})
                    (self.base/"inflight"/path.name).unlink(missing_ok=True)
            return None
    def complete(self,obj):
        uid=obj.get("id","")
        if not isinstance(uid,str) or not ID.fullmatch(uid) or type(obj.get("ok")) is not bool:
            raise ValueError("Invalid result")
        with self.lock:
            if uid not in self.claimed: raise ValueError("Request expired or unknown")
            self.reply(uid,obj)
            self.claimed.pop(uid)
            (self.base/"inflight"/(uid+".json")).unlink(missing_ok=True)
    def clean(self):
        # Orphaned old files from a previous launcher cannot be replayed.
        now=time.time()
        for part in ("inflight","replies"):
            for p in (self.base/part).glob("*.json"):
                try:
                    if not p.is_symlink() and now-p.stat().st_mtime>600:p.unlink(missing_ok=True)
                except OSError:pass

def handler(root,box):
    class Handler(SimpleHTTPRequestHandler):
        def __init__(self,*a,**kw):super().__init__(*a,directory=str(root),**kw)
        def local(self):
            expected=f"127.0.0.1:{self.server.server_port}"
            return self.headers.get("Host")==expected and self.headers.get("Origin",f"http://{expected}")==f"http://{expected}" and self.headers.get("Sec-Fetch-Site","same-origin") in ("same-origin","none")
        def respond(self,status,obj):
            data=json.dumps(obj,separators=(",",":")).encode()
            self.send_response(status);self.send_header("Content-Type","application/json")
            self.send_header("Cache-Control","no-store");self.send_header("Content-Length",str(len(data)));self.end_headers();self.wfile.write(data)
        def do_GET(self):
            if self.path.startswith("/__dream_bridge/"):
                if not self.local(): return self.respond(403,{"error":"Local origin required"})
                if self.path=="/__dream_bridge/info": return self.respond(200,{"token":box.token})
                return self.respond(404,{"error":"Unknown endpoint"})
            return super().do_GET()
        def do_POST(self):
            if not self.path.startswith("/__dream_bridge/"):return self.respond(404,{"error":"Unknown endpoint"})
            if not self.local() or not secrets.compare_digest(self.headers.get("X-Dream-Bridge",""),box.token):
                return self.respond(403,{"error":"Local session required"})
            try:
                n=int(self.headers.get("Content-Length","0"))
                if not 0<n<=MAX:raise ValueError("Invalid request size")
                obj=json.loads(self.rfile.read(n))
                if not isinstance(obj,dict):raise ValueError("Invalid request")
                if self.path=="/__dream_bridge/take":return self.respond(200,{"request":box.take()})
                if self.path=="/__dream_bridge/complete":box.complete(obj);return self.respond(200,{"ok":True})
                return self.respond(404,{"error":"Unknown endpoint"})
            except (ValueError,OSError) as exc:return self.respond(400,{"error":str(exc)})
        def log_message(self,fmt,*args):
            if not self.path.startswith("/__dream_bridge/"):super().log_message(fmt,*args)
    return Handler
