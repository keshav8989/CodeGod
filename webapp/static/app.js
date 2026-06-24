// This file only does two things:
//   1. Send the user's query to our Flask API (/api/search, /api/autocomplete, ...)
//   2. Render whatever JSON comes back.
//
// The actual searching, ranking, and trie logic all happens in the C++
// engine on the server. This file never computes a search result itself.

const form = document.getElementById("search-form");
const input = document.getElementById("query-input");
const autocompleteList = document.getElementById("autocomplete-list");
const metaLine = document.getElementById("meta-line");
const wikiCard = document.getElementById("wiki-card");
const resultsBox = document.getElementById("results");
const emptyState = document.getElementById("empty-state");
const statsLine = document.getElementById("stats-line");

let autocompleteTimer = null;

// ---- run a search ---------------------------------------------------

async function runSearch(query) {
  if (!query.trim()) return;

  metaLine.innerHTML = "searching…";
  wikiCard.classList.add("hidden");
  resultsBox.innerHTML = "";
  emptyState.classList.add("hidden");
  autocompleteList.innerHTML = "";

  try {
    const res = await fetch(`/api/search?q=${encodeURIComponent(query)}`);
    const data = await res.json();
    renderSearchResult(query, data);
  } catch (err) {
    metaLine.innerHTML = `<span class="err">request failed: ${err}</span>`;
  }
}

function renderSearchResult(query, data) {
  const engine = data.engine || {};
  const ai = data.ai_summary;

  if (engine.error) {
    metaLine.innerHTML = `<span class="err">${escapeHtml(engine.error)}</span>`;
    return;
  }

  const count = (engine.results || []).length;
  const ms = engine.elapsed_ms != null ? engine.elapsed_ms.toFixed(3) : "?";
  const mode = engine.boolean ? "boolean" : "ranked (TF-IDF)";
  metaLine.innerHTML =
    `<span class="ok">${count} result(s)</span> for "${escapeHtml(query)}" ` +
    `&middot; ${mode} &middot; ${ms} ms (C++ engine)`;

  // AI overview card (Gemini API -- the external API piece)
  if (ai && ai.answer) {
    wikiCard.classList.remove("hidden");
    wikiCard.innerHTML = `
      <div class="wiki-label">AI overview</div>
      <div class="wiki-title">${escapeHtml(ai.term)}</div>
      <div class="wiki-extract">${escapeHtml(ai.answer)}</div>
    `;
  } else {
    wikiCard.classList.add("hidden");
  }

  // Results from the C++ engine
  if (count === 0) {
    let html = `<p class="suggestion-line">No documents matched.`;
    if (engine.suggestions && engine.suggestions.length) {
      engine.suggestions.forEach((s) => {
        html += ` Did you mean <button data-q="${escapeHtml(s)}">${escapeHtml(s)}</button>?`;
      });
    }
    html += `</p>`;
    resultsBox.innerHTML = html;
    resultsBox.querySelectorAll("button[data-q]").forEach((btn) => {
      btn.addEventListener("click", () => {
        input.value = btn.dataset.q;
        runSearch(btn.dataset.q);
      });
    });
    return;
  }

  resultsBox.innerHTML = engine.results
    .map((r, i) => {
      const gfgUrl = buildGfgUrl(r.filename);
      const gfgLink = `<a class="gfg-link" href="${gfgUrl}" target="_blank" rel="noopener noreferrer">Read on GFG ↗</a>`;
      if (engine.boolean) {
        return `
          <div class="result-card">
            <span class="result-rank">${i + 1}.</span>
            <span class="result-filename">${escapeHtml(r.filename)}</span>
            ${gfgLink}
          </div>`;
      }
      return `
        <div class="result-card">
          <span class="result-rank">${i + 1}.</span>
          <span class="result-filename">${escapeHtml(r.filename)}</span>
          <span class="result-score">score ${r.score.toFixed(4)}</span>
          <div class="result-snippet">${escapeHtml(r.snippet)}</div>
          ${gfgLink}
        </div>`;
    })
    .join("");
}

// ---- autocomplete -----------------------------------------------------

async function fetchAutocomplete(prefix) {
  if (!prefix.trim()) {
    autocompleteList.innerHTML = "";
    return;
  }
  try {
    const res = await fetch(`/api/autocomplete?q=${encodeURIComponent(prefix)}`);
    const data = await res.json();
    renderAutocomplete(data.suggestions || []);
  } catch {
    // autocomplete failures are silent -- not critical to the page working
  }
}

function renderAutocomplete(suggestions) {
  if (!suggestions.length) {
    autocompleteList.innerHTML = "";
    return;
  }
  autocompleteList.innerHTML = suggestions
    .map((s) => `<button data-q="${escapeHtml(s.word)}">${escapeHtml(s.word)}</button>`)
    .join("");
  autocompleteList.querySelectorAll("button[data-q]").forEach((btn) => {
    btn.addEventListener("click", () => {
      input.value = btn.dataset.q;
      autocompleteList.innerHTML = "";
      runSearch(btn.dataset.q);
    });
  });
}

// ---- index stats (footer) ---------------------------------------------

async function loadStats() {
  try {
    const res = await fetch("/api/stats");
    const data = await res.json();
    if (data.error) {
      statsLine.textContent = "stats unavailable";
      return;
    }
    statsLine.textContent =
      `index: ${data.doc_count} document(s), ${data.term_count} unique term(s)`;
  } catch {
    statsLine.textContent = "stats unavailable";
  }
}

// ---- wiring -------------------------------------------------------------

form.addEventListener("submit", (e) => {
  e.preventDefault();
  runSearch(input.value);
});

input.addEventListener("input", () => {
  clearTimeout(autocompleteTimer);
  autocompleteTimer = setTimeout(() => fetchAutocomplete(input.value), 200);
});

document.querySelectorAll(".chip[data-q]").forEach((chip) => {
  chip.addEventListener("click", () => {
    input.value = chip.dataset.q;
    runSearch(chip.dataset.q);
  });
});

// Build a GeeksForGeeks search/article URL from a filename like "binary_search_tree.txt"
function buildGfgUrl(filename) {
  // Strip extension, replace underscores with hyphens for GFG slug style
  const slug = filename.replace(/\.txt$/i, "").replace(/_/g, "-");
  return `https://www.geeksforgeeks.org/${slug}/`;
}

function escapeHtml(str) {
  const div = document.createElement("div");
  div.textContent = str ?? "";
  return div.innerHTML;
}

loadStats();
