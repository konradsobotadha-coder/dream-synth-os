#!/usr/bin/env python3
"""Serve the self-contained Dream Synth installer on loopback only."""
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from pathlib import Path
from dream_bridge import Mailbox, handler
import webbrowser,threading
root=Path(__file__).resolve().parent/'installer'
box=Mailbox();box.clean()
server=ThreadingHTTPServer(('127.0.0.1',0),handler(root,box))
url=f'http://127.0.0.1:{server.server_port}/'
print('Open in Chrome or Edge:',url,flush=True)
threading.Timer(0.5,lambda:webbrowser.open(url)).start()
try:server.serve_forever()
except KeyboardInterrupt:pass
finally:server.server_close()
