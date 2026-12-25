import secrets
import urllib.parse
import webbrowser
from getpass import getpass
from http.server import BaseHTTPRequestHandler, HTTPServer
import re
from pathlib import Path

import requests
#not working rn
config = Path(__file__).parent.joinpath("src", "config.h").read_text()


def read_define(name):
    match = re.search(rf'#define\s+{name}\s+"([^"]*)"', config)
    if not match:
        
        raise SystemExit(f"{name} not found in src/config.h")
    return match.group(1)


CLIENT_ID = read_define("SPOTIFY_CLIENT_ID")
CLIENT_SECRET = read_define("SPOTIFY_CLIENT_SECRET")
REDIRECT_URI = "http://127.0.0.1:8888/callback"
SCOPE = "user-read-currently-playing"
state = secrets.token_urlsafe(16)
result = {}


class Handler(BaseHTTPRequestHandler):
    def do_GET(self):
        query = urllib.parse.urlparse(self.path).query
        params = urllib.parse.parse_qs(query)
        if params.get("state") == [state]:
            result.update(params)
        self.send_response(200)
        self.end_headers()
        self.wfile.write(b"You can close this tab.")


server = HTTPServer(("127.0.0.1", 8888), Handler)

auth_url = "https://accounts.spotify.com/authorize?" + urllib.parse.urlencode({
    "client_id": CLIENT_ID,
    "response_type": "code",
    "redirect_uri": REDIRECT_URI,
    "scope": SCOPE,
    "state": state,
})
webbrowser.open(auth_url)

while not result:
    server.handle_request()

if "code" not in result:
    raise SystemExit(f"Login failed: {result.get('error')}")

response = requests.post(
    "https://accounts.spotify.com/api/token",
    data={
        "grant_type": "authorization_code",
        "code": result["code"][0],
        "redirect_uri": REDIRECT_URI,
    },
    auth=(CLIENT_ID, CLIENT_SECRET),
    timeout=10,
)
response.raise_for_status()
print("Refresh token:", response.json()["refresh_token"])