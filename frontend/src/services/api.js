const API = "http://localhost:8080";

// Always read token from the saved user (single source of truth).
function getToken() {
  try {
    const u = JSON.parse(localStorage.getItem("user") || "null");
    if (u?.token) return u.token;
  } catch {}
  return "";
}

function authHeaders(extra = {}) {
  const t = getToken();
  return {
    ...extra,
    ...(t ? { Authorization: `Bearer ${t}` } : {}),
  };
}

async function safeReadJson(res) {
  const ct = res.headers.get("content-type") || "";
  if (ct.includes("application/json")) return res.json();
  const text = await res.text();
  try {
    return JSON.parse(text);
  } catch {
    return { rawText: text };
  }
}

async function apiFetch(path, options = {}) {
  const url = `${API}${path}`;

  let res;
  try {
    res = await fetch(url, options);
  } catch (e) {
    const err = new Error("NETWORK_ERROR");
    err.isNetworkError = true;
    err.url = url;
    err.original = e;
    throw err;
  }

  const data = await safeReadJson(res);

  if (!res.ok) {
    const err = new Error(data?.message || `HTTP_${res.status}`);
    err.status = res.status;
    err.url = url;
    err.data = data;
    throw err;
  }

  return data;
}

// ---------- AUTH ----------
export function register(data) {
  return apiFetch("/register", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(data),
  });
}

export function login(data) {
  return apiFetch("/login", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(data),
  });
}

// ---------- CHAT (JWT protected) ----------
export function getChatList(rollNo) {
  return apiFetch(`/chat-list/${encodeURIComponent(rollNo)}`, {
    headers: authHeaders(),
  });
}

export function getMessages(r1, r2) {
  return apiFetch(`/messages/${encodeURIComponent(r1)}/${encodeURIComponent(r2)}`, {
    headers: authHeaders(),
  });
}

export function startChat(senderRoll, receiverRoll) {
  return apiFetch("/start-chat", {
    method: "POST",
    headers: authHeaders({ "Content-Type": "application/json" }),
    body: JSON.stringify({ senderRoll, receiverRoll }),
  });
}

export function sendMessage({ sender, receiver, message }) {
  return apiFetch("/send-message", {
    method: "POST",
    headers: authHeaders({ "Content-Type": "application/json" }),
    body: JSON.stringify({ sender, receiver, message }),
  });
}

// ---------- PROFILE (public) ----------
export function getUserProfile(rollNo) {
  return apiFetch(`/user/${encodeURIComponent(rollNo)}`);
}