#!/usr/bin/env python3
"""Exercise mailbox lifecycle and loopback HTTP authorization."""
import json,sys,tempfile,uuid,threading,urllib.request,urllib.error,os,time
from pathlib import Path
from http.server import ThreadingHTTPServer
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"launcher"))
from dream_bridge import Mailbox,handler
with tempfile.TemporaryDirectory() as d:
    base=Path(d)/"bridge";box=Mailbox(base)
    server=ThreadingHTTPServer(("127.0.0.1",0),handler(d,box))
    thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
    url=f"http://127.0.0.1:{server.server_port}"
    def http(endpoint,obj=None,token=None,origin=None):
        headers={}
        if token:headers["X-Dream-Bridge"]=token
        if origin:headers["Origin"]=origin
        if obj is not None:headers["Content-Type"]="application/json"
        r=urllib.request.Request(url+"/__dream_bridge/"+endpoint,data=None if obj is None else json.dumps(obj).encode(),headers=headers)
        try:
            with urllib.request.urlopen(r,timeout=3) as x:return x.status,json.load(x)
        except urllib.error.HTTPError as e:return e.code,json.load(e)
    uid=uuid.uuid4().hex;path=base/"requests"/(uid+".json")
    path.write_text(json.dumps({"id":uid,"op":"list"}))
    assert http("info")[1]["token"]==box.token
    assert http("info",origin="https://evil.example")[0]==403
    assert http("take",{})[0]==403
    assert http("take",{},box.token,"https://evil.example")[0]==403
    assert http("take",{},box.token)[1]["request"]["id"]==uid
    assert http("take",{},box.token)[1]["request"] is None
    assert http("complete",{"id":uid,"ok":True,"names":[None]*40},box.token)[0]==200
    reply=base/"replies"/(uid+".json")
    assert json.loads(reply.read_text())["ok"]
    assert http("complete",{"id":uid,"ok":False},box.token)[0]==400
    old=uuid.uuid4().hex;stale=base/"requests"/(old+".json")
    stale.write_text(json.dumps({"id":old,"op":"write"}));os.utime(stale,(time.time()-80,time.time()-80))
    assert http("take",{},box.token)[1]["request"] is None
    bad=uuid.uuid4().hex;(base/"requests"/(bad+".json")).write_text(json.dumps({"id":bad,"op":"flash"}))
    assert http("take",{},box.token)[1]["request"] is None
    assert not json.loads((base/"replies"/(bad+".json")).read_text())["ok"]
    server.shutdown();server.server_close();thread.join()
print("PASS: local authorization, atomic claim, duplicate result, expired request, disallowed operation.")
