# SPDX-License-Identifier: MIT OR Apache-2.0
# SPDX-FileCopyrightText: Copyright (c) 2026 The DuoSpool Authors
#
# Render the current pce-hucard-2btn claim set from toml-subset.awk records.
# Input records are prefixed with their ledger basename (or @profile), keeping
# the existing strict parser as the only TOML parser in this path.
BEGIN {
  FS = "\t"
  us = "\037"
  invalid = 0
  document = "# Claim inventory: pce-hucard-2btn@r1\n\n"
  document = document "This inventory maps the current ledger entries for profile ID `pce-hucard-2btn` to the existing [r1 profile](../../profiles/pce-hucard-2btn/r1.toml). Ledger entries record the profile ID, not a revision; this document is the current r1 view, not a revision binding in the ledger.\n\n"
}

function fail(code, detail) {
  invalid = 1
  if (reason == "") reason = code (detail == "" ? "" : ": " detail)
}

function begin_file(name) {
  current_file = name
  ended = 0
  saw_data = 0
  delete fields
  delete types
}

function finish_file(    id, p, st) {
  if (current_file == "") return
  if (!ended || !saw_data) fail("parser sentinel missing", current_file)
  if (current_file == "@profile") {
    if (fields["\001profile_id"] != "pce-hucard-2btn" || types["\001profile_id"] != "s") fail("profile identity invalid", "expected pce-hucard-2btn")
    if (fields["\001rev"] != "1" || types["\001rev"] != "i") fail("profile revision invalid", "expected integer 1")
    return
  }
  id = fields["\001id"]
  p = fields["\001profile"]
  st = fields["\001status"]
  if (id != current_file || types["\001id"] != "s") fail("entry ID invalid", current_file)
  if (types["\001profile"] != "s" || p == "") fail("entry profile invalid", current_file)
  if (p != "pce-hucard-2btn") return
  if (fields["\001statement"] == "" || types["\001statement"] != "s") fail("statement invalid", id)
  if (st !~ /^(open|assumed|supported|refuted|deferred|withdrawn)$/ || types["\001status"] != "s") fail("status invalid", id)
  if (types["\001sources"] != "a" || fields["\001sources"] == "") fail("sources invalid", id)
  if (types["\001evidence"] != "a") fail("evidence invalid", id)
  if (types["\001disagreement"] != "s" || types["\001pinning_test"] != "s") fail("limits invalid", id)
  if (id in seen_id) fail("duplicate claim ID", id)
  else {
    seen_id[id] = 1
    order[++claim_count] = id
  }
  for (p in fields) {
    if (substr(p, 1, 1) == "\001") {
      k = substr(p, 2)
      claim[id, k] = fields[p]
      claim_type[id, k] = types[p]
    }
  }
  status_count[st]++
}

function safe_target(path,    mapped) {
  mapped = path
  if (mapped == "research/SUMMARY.md" || mapped == "SUMMARY.md") mapped = "docs/evidence/research/SUMMARY.md"
  if (mapped == "research/PITFALLS.md" || mapped == "PITFALLS.md") mapped = "docs/evidence/research/PITFALLS.md"
  if (mapped == "" || mapped ~ /^\// || mapped ~ /(^|\/)\.\.?($|\/)/ || mapped !~ /^[A-Za-z0-9_.\/-]+$/ || !(mapped in safe_path)) return ""
  return mapped
}

function esc(s,    i, c, out) {
  out = ""
  for (i = 1; i <= length(s); i++) {
    c = substr(s, i, 1)
    if (c == "&") out = out "&amp;"
    else if (c == "<") out = out "&lt;"
    else if (c == ">") out = out "&gt;"
    else if (c == "|") out = out "\\|"
    else if (c == "\\") out = out "\\\\"
    else if (c == "*") out = out "\\*"
    else if (c == "_") out = out "\\_"
    else if (c == "`") out = out "&#96;"
    else if (c == "[") out = out "\\["
    else if (c == "]") out = out "\\]"
    else if (c == "!") out = out "\\!"
    else if (c == "#") out = out "\\#"
    else if (c == "~") out = out "\\~"
    else out = out c
  }
  return out
}

function inert_ref(s,    escaped, i, c, out, lower, url_scheme, www_prefix) {
  escaped = esc(s)
  lower = tolower(s)
  url_scheme = (lower ~ /^[a-z][a-z0-9+.-]*:\/\// || lower ~ /^mailto:/)
  www_prefix = (substr(lower, 1, 4) == "www.")
  out = ""
  for (i = 1; i <= length(escaped); i++) {
    c = substr(escaped, i, 1)
    if (c == ":" && url_scheme) out = out "&#58;"
    else if (c == "@") out = out "&#64;"
    else if (c == "." && i == 4 && www_prefix) out = out "&#46;"
    else out = out c
  }
  return out
}

function cite_link(token,    n, a, i, target, out, mapped) {
  out = ""
  n = split(token, a, "+")
  for (i = 1; i <= n; i++) {
    if (i > 1) out = out "+"
    if (a[i] in cite_line) out = out "[" esc(a[i]) "](../../fixtures/lib/cites.txt#L" cite_line[a[i]] ")"
    else return ""
  }
  return out
}

function link_token(token,    linked, target) {
  linked = cite_link(token)
  if (linked != "") return linked
  target = safe_target(token)
  if (target != "") return "[" esc(token) "](../../" target ")"
  return inert_ref(token)
}

function linked_text(s,    i, c, token, out) {
  out = ""
  token = ""
  for (i = 1; i <= length(s); i++) {
    c = substr(s, i, 1)
    if (c == " " || c == "\t") {
      if (token != "") out = out link_token(token)
      token = ""
      out = out c
    } else token = token c
  }
  if (token != "") out = out link_token(token)
  return out
}

function path_with_suffix(ref,    colon, path, suffix, target) {
  colon = index(ref, ": ")
  if (colon > 0) {
    path = substr(ref, 1, colon - 1)
    suffix = substr(ref, colon)
    target = safe_target(path)
    if (target != "") return "[" esc(path) "](../../" target ")" esc(suffix)
  }
  return linked_text(ref)
}

function joined_array(value, kind, id,    n, a, i, item, one, ref, rest, bar, out, colon, path, suffix, target, sep) {
  if (value == "") return ""
  n = split(value, a, us)
  out = ""
  for (i = 1; i <= n; i++) {
    item = a[i]
    one = ""
    if (kind == "evidence") {
      bar = index(item, "|")
      if (!bar) { fail("evidence item invalid", id); continue }
      ref = substr(item, bar + 1)
      colon = index(ref, ": ")
      if (colon > 0) {
        path = substr(ref, 1, colon - 1)
        suffix = substr(ref, colon)
        target = safe_target(path)
        if (target != "") ref = "[" esc(path) "](../../" target ")" esc(suffix)
        else ref = linked_text(ref)
      } else ref = linked_text(ref)
      one = esc(substr(item, 1, bar - 1)) " — " ref
    } else {
      bar = index(item, "|")
      if (!bar) { fail("source item invalid", id); continue }
      rest = substr(item, bar + 1)
      bar = index(rest, "|")
      if (!bar) { fail("source item invalid", id); continue }
      ref = substr(rest, 1, bar - 1)
      rest = substr(rest, bar + 1)
      one = esc(substr(item, 1, index(item, "|") - 1)) " — " linked_text(ref) " — " esc(rest)
    }
    if (out != "") out = out "<br>"
    out = out one
  }
  return out
}

function render_claim(id,    evidence, sources, limits, withheld, pin, origin, assumption, disagreement, revisit) {
  evidence = joined_array(claim[id, "evidence"], "evidence", id)
  if (evidence == "") evidence = "No recorded evidence"
  sources = joined_array(claim[id, "sources"], "sources", id)
  limits = "Disagreement: " esc(claim[id, "disagreement"])
  assumption = claim[id, "assumption"]
  if (assumption != "") limits = limits "<br>Assumption: " esc(assumption)
  withheld = claim[id, "withheld"]
  if (withheld != "") limits = limits "<br>Withheld: " esc(gsub_array(withheld))
  pin = claim[id, "pinning_test"]
  if (claim[id, "evidence"] == "" && pin != "") limits = limits "<br>Pinning: " esc(pin)
  origin = claim[id, "origin"]
  if (origin != "") limits = limits "<br>Origin: " esc(origin)
  revisit = claim[id, "revisit_phase"]
  if (revisit != "") limits = limits "<br>Revisit phase: " esc(revisit)
  document = document sprintf("| [%s](../../ledger/entries/%s.toml) | %s | %s | %s | %s%s%s |\n", esc(id), id, esc(claim[id, "statement"]), esc(claim[id, "status"]), evidence, sources, (sources != "" ? "<br>" : ""), limits)
}

function gsub_array(value,    n, a, i, out) {
  n = split(value, a, us)
  out = ""
  for (i = 1; i <= n; i++) {
    if (i > 1) out = out "; "
    out = out esc(a[i])
  }
  return out
}

FILENAME == safe_file {
  safe_path[$0] = 1
  next
}

FILENAME == cite_file {
  if (NF >= 2 && $1 !~ /^#/) cite_line[$1] = $2
  next
}

{
  if (NF < 3) { fail("parser record malformed", FILENAME ":" FNR); next }
  name = $1
  if (name != current_file) {
    finish_file()
    begin_file(name)
  }
  if (ended) { fail("record after parser sentinel", current_file); next }
  if ($2 == "ERR") {
    if (NF != 5) fail("parser error record malformed", current_file)
    else fail("parser error", current_file ":" $3)
    next
  }
  if ($2 == "END") {
    if (NF != 3) fail("parser sentinel malformed", current_file)
    ended = 1
    next
  }
  if (NF != 6) { fail("parser record malformed", FILENAME ":" FNR); next }
  saw_data = 1
  table = $2
  key = $3
  if (current_file == "@profile" && table != "") next
  if (table != "" || key == "") { fail("unexpected ledger table", current_file); next }
  fields["\001" key] = $5
  types["\001" key] = $4
}

END {
  finish_file()
  if (!invalid && claim_count == 0) fail("no matching profile claims", "pce-hucard-2btn")
  if (invalid) {
    printf "PROFILE_INVENTORY_INPUT %s\n", (reason == "" ? "invalid input" : reason) > "/dev/stderr"
    exit 1
  }
  document = document sprintf("\nCounts: %d total; supported %d; assumed %d; open %d; deferred %d; refuted %d; withdrawn %d.\n\n", claim_count, status_count["supported"], status_count["assumed"], status_count["open"], status_count["deferred"], status_count["refuted"], status_count["withdrawn"])
  document = document "E0 establishes repeatability only. E4 is differential triage only. Neither qualifies a claim for support. See the [evidence-tier policy](../../docs/decisions/0008-evidence-tier-policy.md).\n\n"
  document = document "| Claim | Statement | Status | Evidence | Sources and limits |\n"
  document = document "| --- | --- | --- | --- | --- |\n"
  for (i = 1; i <= claim_count; i++) render_claim(order[i])
  printf "%s", document
}
