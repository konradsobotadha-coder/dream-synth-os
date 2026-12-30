#!/usr/bin/env python3
"""Serve the self-contained Dream Synth installer on loopback only."""
from http.server import ThreadingHTTPServer,SimpleHTTPRequestHandler
from pathlib import Path
from functools import partial
import webbrowser,threading
root=Path(__file__).resolve().parent/'installer'
server=ThreadingHTTPServer(('127.0.0.1',0),partial(SimpleHTTPRequestHandler,directory=str(root)))
url=f'http://127.0.0.1:{server.server_port}/'
print('Open in Chrome or Edge:',url,flush=True)
threading.Timer(0.5,lambda:webbrowser.open(url)).start()
try:server.serve_forever()
except KeyboardInterrupt:pass
finally:server.server_close()
