"""
Flask backend for CodeGod -- a Google-style search engine for DSA concepts.

How it works (the whole point of this file):
  1. Browser sends a query to /api/search
  2. This file runs the COMPILED C++ BINARY as a subprocess, passing the
     query as a command-line argument
  3. The C++ binary does ALL the real work (TF-IDF ranking, inverted index,
     trie lookups -- all your original DSA logic, untouched) and prints
     one line of JSON to stdout
  4. This file reads that JSON, also asks Gemini (Google AI Studio) for a
     short AI-generated answer to the query -- like Google's AI Overview --
     merges both, and returns them to the browser as one JSON response

Flask never re-implements the search logic. It is a thin bridge between
the browser, your C++ program, and the Gemini API.
"""

import json
import os
import platform
import subprocess
from pathlib import Path

import requests
from flask import Flask, jsonify, render_template, request

app = Flask(__name__)

BASE_DIR = Path(__file__).resolve().parent
ENGINE_DIR = BASE_DIR / "cpp_engine"
_BIN_NAME = "searchengine.exe" if platform.system() == "Windows" else "searchengine"
ENGINE_BIN = ENGINE_DIR / _BIN_NAME
DATA_DIR = ENGINE_DIR / "data"

# Put your Gemini API key here, or set it as an environment variable named
# GEMINI_API_KEY (recommended -- keeps the key out of your source code).
GEMINI_API_KEY = os.environ.get("GEMINI_API_KEY", "PASTE_YOUR_KEY_HERE")
GEMINI_MODEL = "gemini-2.5-flash"
GEMINI_URL = (
    f"https://generativelanguage.googleapis.com/v1beta/models/"
    f"{GEMINI_MODEL}:generateContent"
)


def run_engine(*args: str) -> dict:
    """
    Run the compiled C++ engine in JSON mode and parse its output.

    Example:
        run_engine("search", "graph")
        -> calls: ./searchengine --folder data --json search "graph"
    """
    cmd = [str(ENGINE_BIN), "--folder", str(DATA_DIR), "--json", *args]
    try:
        proc = subprocess.run(
            cmd,
            capture_output=True,
            text=True,
            timeout=10,
        )
    except subprocess.TimeoutExpired:
        return {"error": "Search engine timed out"}

    if proc.returncode != 0 and not proc.stdout.strip():
        return {"error": proc.stderr.strip() or "Search engine failed"}

    try:
        return json.loads(proc.stdout.strip())
    except json.JSONDecodeError:
        return {"error": "Could not parse engine output", "raw": proc.stdout}


def fetch_ai_summary(query: str) -> dict | None:
    """
    The external API piece. Asks Gemini for a short, direct explanation of
    the searched DSA term -- shown as the "AI overview" card above the
    C++ engine's search results, like Google's AI Overview.

    Returns None if the key isn't set, the request fails, or Gemini
    returns nothing useful. This is a nice-to-have: if it fails, the
    core search results from the C++ engine still work independently.
    """
    if not GEMINI_API_KEY or GEMINI_API_KEY == "PASTE_YOUR_KEY_HERE":
        return None

    term = query.strip().split(" AND ")[0].split(" OR ")[0].split(" NOT ")[0].strip()
    if not term:
        return None

    prompt = (
        f"In 2-3 short sentences, explain the data structures / algorithms "
        f"concept \"{term}\" to a computer science student. Be direct and "
        f"technical, no preamble like 'Sure!' or 'Great question'."
    )

    try:
        resp = requests.post(
            GEMINI_URL,
            headers={
                "x-goog-api-key": GEMINI_API_KEY,
                "Content-Type": "application/json",
            },
            json={"contents": [{"parts": [{"text": prompt}]}]},
            timeout=6,
        )
        if resp.status_code != 200:
            return None
        data = resp.json()
        candidates = data.get("candidates", [])
        if not candidates:
            return None
        parts = candidates[0].get("content", {}).get("parts", [])
        if not parts:
            return None
        text = parts[0].get("text", "").strip()
        if not text:
            return None
        return {"term": term, "answer": text}
    except requests.RequestException:
        return None
    except (KeyError, IndexError, ValueError):
        return None


@app.route("/")
def index():
    return render_template("index.html")


@app.route("/api/search")
def api_search():
    query = request.args.get("q", "").strip()
    if not query:
        return jsonify({"error": "Empty query"}), 400

    engine_result = run_engine("search", query)
    ai_summary = fetch_ai_summary(query)

    return jsonify({
        "engine": engine_result,
        "ai_summary": ai_summary,
    })


@app.route("/api/autocomplete")
def api_autocomplete():
    prefix = request.args.get("q", "").strip()
    if not prefix:
        return jsonify({"prefix": "", "suggestions": []})
    return jsonify(run_engine("autocomplete", prefix))


@app.route("/api/spellcheck")
def api_spellcheck():
    word = request.args.get("q", "").strip()
    if not word:
        return jsonify({"error": "Empty word"}), 400
    return jsonify(run_engine("spellcheck", word))


@app.route("/api/stats")
def api_stats():
    return jsonify(run_engine("stats"))


if __name__ == "__main__":
    if not ENGINE_BIN.exists():
        raise SystemExit(
            f"Engine binary not found at {ENGINE_BIN}.\n"
            f"Build it first: cd {ENGINE_DIR} && make"
        )
    app.run(debug=True, port=5000)
