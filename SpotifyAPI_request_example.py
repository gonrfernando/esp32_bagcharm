import re
from pathlib import Path

import requests

config = Path(__file__).parent.joinpath("src", "config.h").read_text()

def read_define(name):
    match = re.search(rf'#define\s+{name}\s+"([^"]*)"', config)
    if not match:
        raise SystemExit(f"{name} not found in src/config.h")
    return match.group(1)

# 1. Get an access token
token_response = requests.post(
    "https://accounts.spotify.com/api/token",
    data={
        "grant_type": "refresh_token",
        "refresh_token": read_define("SPOTIFY_REFRESH_TOKEN"),
    },
    auth=(read_define("SPOTIFY_CLIENT_ID"), read_define("SPOTIFY_CLIENT_SECRET")),
    timeout=10,
)
token_response.raise_for_status()
access_token = token_response.json()["access_token"]

# 2. Ask what's playing
response = requests.get(
    "https://api.spotify.com/v1/me/player/currently-playing",
    headers={"Authorization": f"Bearer {access_token}"},
    timeout=10,
)

if response.status_code == 204:
    print("Nothing is playing")
else:
    response.raise_for_status()
    item = response.json().get("item")
    if item and item.get("artists"):
        print(item["name"], "-", item["artists"][0]["name"])
        images = item["album"]["images"]
    else:
        print("Playing something that isn't a song")
        

for image in images:
    print(image["width"], "x", image["height"], image["url"])

if images:
    cover = requests.get(images[1]["url"], timeout=10)
    cover.raise_for_status()
    Path(__file__).parent.joinpath("cover.jpg").write_bytes(cover.content)