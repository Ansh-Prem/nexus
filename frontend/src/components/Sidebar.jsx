import { useEffect, useMemo, useRef, useState } from "react";
import { useAuth } from "../context/AuthContext";
import { getChatList, getUserProfile } from "../services/api";
import NewChatModal from "./NewChatModal";
import { useTheme } from "../context/ThemeContext";
import Toast from "./Toast";

/* ----------------- Date helpers ----------------- */
function parseMongoDate(ts) {
  if (!ts) return null;

  // ISO string
  if (typeof ts === "string") {
    const d = new Date(ts);
    return isNaN(d.getTime()) ? null : d;
  }

  // millis number
  if (typeof ts === "number") {
    const d = new Date(ts);
    return isNaN(d.getTime()) ? null : d;
  }

  // Extended JSON
  if (typeof ts === "object" && ts.$date !== undefined) {
    const x = ts.$date;

    // {"$date":"2026-...Z"}
    if (typeof x === "string") {
      const d = new Date(x);
      return isNaN(d.getTime()) ? null : d;
    }

    // {"$date": 1700000000000}
    if (typeof x === "number") {
      const d = new Date(x);
      return isNaN(d.getTime()) ? null : d;
    }

    // {"$date":{"$numberLong":"1700000000000"}} OR number
    if (typeof x === "object" && x.$numberLong !== undefined) {
      const n = Number(x.$numberLong);
      const d = new Date(n);
      return isNaN(d.getTime()) ? null : d;
    }
  }

  return null;
}

/** Date embedded in Mongo ObjectId (first 4 bytes) */
function dateFromObjectId(oid) {
  if (!oid || typeof oid !== "string" || oid.length < 8) return null;
  const seconds = parseInt(oid.slice(0, 8), 16);
  if (!Number.isFinite(seconds)) return null;
  const d = new Date(seconds * 1000);
  return isNaN(d.getTime()) ? null : d;
}

function isSameDay(a, b) {
  return (
    a.getFullYear() === b.getFullYear() &&
    a.getMonth() === b.getMonth() &&
    a.getDate() === b.getDate()
  );
}

/**
 * ✅ Sidebar time:
 * Prefer updatedAt (from backend chat doc),
 * else fallbackOid (last message _id),
 * else ""
 */
function formatTimeCompact(ts, fallbackOid) {
  const d = parseMongoDate(ts) || dateFromObjectId(fallbackOid);
  if (!d) return "";

  const now = new Date();
  const t = d.toLocaleTimeString([], { hour: "2-digit", minute: "2-digit" });

  if (!isSameDay(d, now)) {
    const dd = d.toLocaleDateString([], { day: "2-digit", month: "short" });
    return `${dd} ${t}`;
  }
  return t;
}

/* ----------------- String helpers ----------------- */
function safeStr(x) {
  return typeof x === "string" ? x : "";
}

function clampOneLine(s, max = 46) {
  const t = safeStr(s).replace(/\s+/g, " ").trim();
  if (!t) return "";
  return t.length > max ? t.slice(0, max - 1) + "…" : t;
}

function initialsFromNameOrRoll(name, roll) {
  const n = safeStr(name).trim();
  if (n) {
    const parts = n.split(/\s+/).filter(Boolean);
    if (parts.length === 1) return parts[0].slice(0, 2).toUpperCase();
    return (parts[0][0] + parts[parts.length - 1][0]).toUpperCase();
  }
  const r = safeStr(roll).trim();
  return r ? r.slice(0, 2).toUpperCase() : "??";
}

function isLikelyOfflineError(err) {
  const msg = String(err?.message || err || "");
  return (
    msg.includes("Failed to fetch") ||
    msg.includes("ERR_CONNECTION_REFUSED") ||
    msg.includes("NetworkError") ||
    msg.includes("Load failed")
  );
}

/* ----------------- Extractors ----------------- */
function extractPeerRoll(c, myRoll) {
  return (
    c.withRoll ||
    c.with ||
    c.peerRoll ||
    c.peer ||
    c.other ||
    (Array.isArray(c.participants) ? c.participants.find((x) => x !== myRoll) : "") ||
    ""
  );
}

function extractLastMessageText(c) {
  const m = c.lastMessage ?? c.last ?? c.last_message ?? c.preview ?? null;

  if (!m) return "";
  if (typeof m === "string") return m;

  if (typeof m === "object") {
    return (
      safeStr(m.message) ||
      safeStr(m.text) ||
      safeStr(m.body) ||
      safeStr(m.content) ||
      ""
    );
  }

  return "";
}

/**
 * ✅ updatedAt extractor:
 * - If lastMessage is an object and has a timestamp => use it
 * - Else use chat.updatedAt
 * - Else fallback
 */
function extractUpdatedAt(c) {
  const m = c.lastMessage ?? c.last ?? c.last_message ?? null;

  const lastMsgTs =
    typeof m === "object"
      ? (m.timestamp || m.time || m.createdAt || m.updatedAt || m.sentAt || null)
      : null;

  return (
    lastMsgTs ||
    c.updatedAt ||
    c.updated_at ||
    c.lastTimestamp ||
    c.last_time ||
    c.timestamp ||
    null
  );
}

/**
 * ✅ fallback oid ONLY from last message id (if backend ever returns it)
 * NOTE: backend you posted returns lastMessage as string, so this is just a fallback.
 */
function extractFallbackOid(c) {
  const m = c.lastMessage ?? c.last ?? c.last_message ?? null;

  const oid =
    (typeof m === "object" ? (m?._id?.$oid || m?._id) : null) || "";

  return typeof oid === "string" ? oid : "";
}

export default function Sidebar({ activePeerRoll, onSelectPeer }) {
  const { user, logout } = useAuth();
  const { dark, toggle } = useTheme();
  const myRoll = user?.rollNo;

  const [list, setList] = useState([]);
  const [showNew, setShowNew] = useState(false);
  const [q, setQ] = useState("");
  const [toast, setToast] = useState(null);

  const [profiles, setProfiles] = useState({});
  const inFlightRef = useRef(new Set());

  const lastOfflineToastRef = useRef(0);
  const offlineRef = useRef(false);

  const showToast = (text, variant = "info") => setToast({ text, variant });

  const load = async () => {
    if (!myRoll) return;

    try {
      const res = await getChatList(myRoll);
      const arr = Array.isArray(res) ? res : res?.chats || res?.list || res?.data || [];
      setList(Array.isArray(arr) ? arr : []);

      if (offlineRef.current) {
        offlineRef.current = false;
        showToast("Backend connection restored ✅", "success");
      }
    } catch (e) {
      console.warn("[Sidebar] getChatList failed", e);
      setList([]);

      const now = Date.now();
      const offline = isLikelyOfflineError(e);

      if (offline) {
        offlineRef.current = true;
        if (now - lastOfflineToastRef.current > 9000) {
          lastOfflineToastRef.current = now;
          showToast("Backend not reachable (is the server running?)", "error");
        }
      } else {
        if (now - lastOfflineToastRef.current > 9000) {
          lastOfflineToastRef.current = now;
          showToast(
            e?.status === 401 ? "Unauthorized: please login again" : "Failed to load chat list",
            "warn"
          );
        }
      }
    }
  };

  useEffect(() => {
    load();
    const t = setInterval(load, 4000);
    return () => clearInterval(t);
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [myRoll]);

  const normalized = useMemo(() => {
    const arr = Array.isArray(list) ? list : [];

    const norm = arr
      .map((c) => {
        const peerRoll = extractPeerRoll(c, myRoll);
        const lastMessage = clampOneLine(extractLastMessageText(c)) || "";
        const updatedAt = extractUpdatedAt(c);
        const fallbackOid = extractFallbackOid(c);

        return {
          chatId: c.chatId || c.id || c._id?.$oid || c._id || peerRoll,
          peerRoll,
          lastMessage,
          updatedAt,
          fallbackOid,
        };
      })
      .filter((x) => x.peerRoll);

    norm.sort((a, b) => {
      const da = parseMongoDate(a.updatedAt) || dateFromObjectId(a.fallbackOid);
      const db = parseMongoDate(b.updatedAt) || dateFromObjectId(b.fallbackOid);
      return (db?.getTime() || 0) - (da?.getTime() || 0);
    });

    return norm;
  }, [list, myRoll]);

  const filtered = useMemo(() => {
    const qq = q.trim().toLowerCase();
    if (!qq) return normalized;

    return normalized.filter((c) => {
      const peer = c.peerRoll.toLowerCase();
      const prof = profiles[c.peerRoll];
      const name = safeStr(prof?.name).toLowerCase();
      return peer.includes(qq) || name.includes(qq);
    });
  }, [normalized, q, profiles]);

  useEffect(() => {
    const run = async () => {
      if (!myRoll) return;

      for (const item of filtered) {
        const roll = item.peerRoll;
        if (!roll) continue;

        if (profiles[roll] !== undefined) continue;
        if (inFlightRef.current.has(roll)) continue;

        inFlightRef.current.add(roll);

        try {
          const r = await getUserProfile(roll);
          if (r?.status === "success" && r.user) {
            setProfiles((prev) => ({ ...prev, [roll]: r.user }));
          } else {
            setProfiles((prev) => ({ ...prev, [roll]: null }));
          }
        } catch {
          setProfiles((prev) => ({ ...prev, [roll]: null }));
        } finally {
          inFlightRef.current.delete(roll);
        }
      }
    };

    run();
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [filtered, myRoll]);

  return (
    <div className="sidebar">
      {/* Top */}
      <div className="sidebarTop">
        <div>
          <div className="brand">NEXUS</div>
          <div className="small">Roll-based Chat</div>

          <div style={{ marginTop: 10 }} className="profileChip">
            <div
              className="avatar"
              style={{ height: 36, width: 36, borderRadius: 14 }}
              title={user?.name || myRoll || ""}
            >
              {initialsFromNameOrRoll(user?.name, myRoll)}
            </div>
            <div>
              <div className="name">{user?.name || "User"}</div>
              <div className="roll">Roll: {myRoll || "-"}</div>
            </div>
          </div>
        </div>

        <div style={{ display: "flex", flexDirection: "column", gap: 10 }}>
          <button
            className="iconBtn"
            title="Theme"
            onClick={() => {
              toggle();
              showToast(dark ? "Light mode" : "Dark mode", "info");
            }}
          >
            {dark ? "☀️" : "🌙"}
          </button>

          <button className="iconBtn" title="New Chat" onClick={() => setShowNew(true)}>
            ➕
          </button>

          <button
            className="iconBtn"
            title="Logout"
            onClick={() => {
              logout();
              showToast("Logged out", "info");
            }}
          >
            ⎋
          </button>
        </div>
      </div>

      {/* Search */}
      <div className="searchBar">
        <input
          className="searchInput"
          placeholder="Search roll or name..."
          value={q}
          onChange={(e) => setQ(e.target.value)}
        />
      </div>

      {/* Chat list */}
      <div className="chatList">
        {filtered.length === 0 ? (
          <div className="emptySub" style={{ padding: 14 }}>
            No chats yet. Click <b>➕</b> to start one.
          </div>
        ) : (
          filtered.map((c) => {
            const peer = c.peerRoll;
            const active = peer === activePeerRoll;

            const prof = profiles[peer]; // object | null | undefined
            const title = prof?.name ? prof.name : peer;

            const showRollLine = !!prof?.name; // only if name exists
            const emailLine = safeStr(prof?.email);
            const phoneLine = safeStr(prof?.phone);
            const subLine2 = [emailLine, phoneLine].filter(Boolean).join(" • ");

            // ✅ last sent time from updatedAt (backend), else fallbackOid
            const when = formatTimeCompact(c.updatedAt, c.fallbackOid);

            // ✅ no flat dash: if no time, render nothing
            const last = c.lastMessage || "";

            return (
              <div
                key={c.chatId || peer}
                className={`chatItem ${active ? "active" : ""}`}
                onClick={() => onSelectPeer(peer)}
              >
                <div className="chatRow">
                  <div className="avatar" title={title}>
                    {initialsFromNameOrRoll(prof?.name, peer)}
                  </div>

                  <div style={{ flex: 1 }}>
                    <div className="chatRowTop">
                      <div className="chatPeer">{title}</div>

                      {/* ✅ only show time if it exists */}
                      {when ? (
                        <div className="chatTime" style={{ marginLeft: 10 }}>
                          {when}
                        </div>
                      ) : null}
                    </div>

                    {/* ✅ old details back, but ONLY if present (no flat lines) */}
                    {showRollLine ? (
                      <div className="chatPreview" style={{ marginTop: 3 }}>
                        Roll: {peer}
                      </div>
                    ) : null}

                    {subLine2 ? (
                      <div className="chatPreview" style={{ marginTop: 2 }}>
                        {subLine2}
                      </div>
                    ) : null}

                    <div className="chatPreview" style={{ marginTop: 6 }}>
                      {last ? last : "No messages yet"}
                    </div>
                  </div>
                </div>
              </div>
            );
          })
        )}
      </div>

      {/* New chat modal */}
      {showNew && (
        <NewChatModal
          onClose={() => setShowNew(false)}
          onCreated={(peerRoll) => {
            setShowNew(false);
            if (peerRoll) {
              showToast(`Chat started with ${peerRoll}`, "success");
              onSelectPeer(peerRoll);
            }
            load();
          }}
          onNotify={(text, variant) => showToast(text, variant)}
        />
      )}

      {/* Toast */}
      {toast && <Toast text={toast.text} variant={toast.variant} onClose={() => setToast(null)} />}
    </div>
  );
}