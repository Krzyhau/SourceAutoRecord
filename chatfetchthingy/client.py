import asyncio
import os
import socket
import struct
import time
from playwright.async_api import async_playwright

CHANNEL_NAME = "jerma985"
CHAT_RENDER_URL = f"https://nightdev.com/hosted/obschat/?channel={CHANNEL_NAME}"
TARGET_CLASS = "chat_line"

def script_path(relative_path):
    return os.path.join(os.path.dirname(__file__), relative_path)

CSS_PATH = script_path("chat-style.css")
OBSERVER_SCRIPT_PATH = script_path("chat-observer.js")

sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
sock.connect(("127.0.0.1", 5001))

if not sock:
    raise ConnectionError("Failed to connect to image receiver.")

async def on_playwright_start(playwright):
    browser = await playwright.chromium.launch(headless=True)
    page = await browser.new_page()

    await page.goto(CHAT_RENDER_URL)

    with open(CSS_PATH) as style_file:
        await page.add_style_tag(content=style_file.read())

    async def new_chat_message_callback(chat_div_uuid):
        chat_div = await page.query_selector(f"[data-uuid='{chat_div_uuid}']")
        await on_new_chat_message_detected(chat_div)

    await page.expose_function("alertNewChatMessage", new_chat_message_callback)
    with open(OBSERVER_SCRIPT_PATH) as script_file:
        await page.add_script_tag(content=script_file.read())

    print("Awaiting chat messages...")
    await asyncio.Event().wait()

async def on_new_chat_message_detected(chat_div):
    chat_text = await chat_div.inner_text()
    print(f"MSG -> {chat_text}")

    try:
        image_bytes = await chat_div.screenshot(omit_background=True)
        image_size = len(image_bytes)
        sock.sendall(struct.pack("!I", image_size))
        sock.sendall(image_bytes)
    except Exception as e:
        print(f"Error capturing/sending chat message image: {e}")

async def run():
    async with async_playwright() as p:
        await on_playwright_start(p)
asyncio.run(run())

