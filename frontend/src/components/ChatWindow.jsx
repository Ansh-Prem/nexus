// C:\Users\premh\Desktop\BOOST\nexus\frontend\src\components\ChatWindow.jsx

import { useEffect, useMemo, useRef, useState } from "react";
import { useAuth } from "../context/AuthContext";
import { getMessages, sendMessage } from "../services/api";
import MessageBubble from "./MessageBubble";
import Toast from "./Toast";

/**
 * Parse Mongo timestamp formats:
 * 1) "2026-02-28T14:02:58.000Z"
 * 2) { "$date": "2026-02-28T14:02:58.000Z" }
 * 3) { "$date": { "$numberLong": "1700000000000" } }
 */
function parseMongoDate(ts) {
  if (!ts) return null;

  if (typeof ts === "string") {
    const d = new Date(ts);
    return isNaN(d.getTime()) ? null : d;
  }

  if (typeof ts === "object" && ts.$date) {
    if (typeof ts.$date === "string") {
      const d = new Date(ts.$date);
      return isNaN(d.getTime()) ? null : d;
    }
    if (typeof ts.$date === "object" && ts.$date.$numberLong) {
      const n = Number(ts.$date.$numberLong);
      const d = new Date(n);
      return isNaN(d.getTime()) ? null : d;
    }
  }

  return null;
}

function startOfDay(d) {
  return new Date(d.getFullYear(), d.getMonth(), d.getDate());
}

function dateLabelFromDate(d) {
  if (!d) return "Messages";

  const now = new Date();
  const diffDays = Math.round(
    (startOfDay(now) - startOfDay(d)) / (1000 * 60 * 60 * 24)
  );

  if (diffDays === 0) return "Today";
  if (diffDays === 1) return "Yesterday";
  return d.toLocaleDateString();
}

function humanApiError(e) {
  if (e?.isNetworkError || e?.message === "NETWORK_ERROR") {
    return "Backend not reachable (server down?)";
  }
  if (e?.status === 401) return "Unauthorized (token expired). Please login again.";
  if (e?.status === 403) return "Forbidden (not allowed).";
  if (e?.status === 404) return "Endpoint not found (404). Backend route mismatch.";
  if (e?.status >= 500) return "Backend error (5xx). Check server logs.";
  return e?.message || "Request failed";
}

export default function ChatWindow({ activePeerRoll }) {
  const { user } = useAuth();
  const myRoll = user?.rollNo;

  const [messages, setMessages] = useState([]);
  const [text, setText] = useState("");
  const [loading, setLoading] = useState(false);

  const [toast, setToast] = useState(null);
  const showToast = (t, variant = "info") => setToast({ text: t, variant });

  const lastToastRef = useRef(0);
  const bottomRef = useRef(null);

  const loadMessages = async () => {
    if (!myRoll || !activePeerRoll) {
      setMessages([]);
      return;
    }

    setLoading(true);

    try {
      const res = await getMessages(myRoll, activePeerRoll);

      // backend returns: {status, chatId, messages:[...]}
      const list = Array.isArray(res) ? res : res?.messages || [];

      const normalized = list.map((m) => {
        const d = parseMongoDate(
          m._tsISO || m.timestamp || m.time || m.createdAt || m.updatedAt
        );
        return {
          ...m,
          _tsISO: d ? d.toISOString() : null,
        };
      });

      normalized.sort((a, b) => {
        const ta = a._tsISO ? new Date(a._tsISO).getTime() : 0;
        const tb = b._tsISO ? new Date(b._tsISO).getTime() : 0;
        return ta - tb;
      });

      setMessages(normalized);
    } catch (e) {
      console.error("[ChatWindow] getMessages error", e);
      setMessages([]);

      const now = Date.now();
      if (now - lastToastRef.current > 7000) {
        lastToastRef.current = now;
        showToast(humanApiError(e), "error");
      }
    } finally {
      setLoading(false);
    }
  };

  useEffect(() => {
    loadMessages();
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [myRoll, activePeerRoll]);

  useEffect(() => {
    bottomRef.current?.scrollIntoView({ behavior: "smooth" });
  }, [messages]);

  const grouped = useMemo(() => {
    const out = [];
    let lastLabel = "";

    for (const m of messages) {
      const d = m._tsISO ? new Date(m._tsISO) : null;
      const label = dateLabelFromDate(d);

      if (label !== lastLabel) {
        out.push({ type: "sep", label });
        lastLabel = label;
      }
      out.push({ type: "msg", m });
    }

    return out;
  }, [messages]);

  const onSend = async () => {
    if (!myRoll || !activePeerRoll) return;

    const msgText = text.trim();
    if (!msgText) return;

    const nowISO = new Date().toISOString();

    const optimistic = {
      sender: myRoll,
      receiver: activePeerRoll,
      message: msgText,
      timestamp: nowISO,
      createdAt: nowISO,
      _tsISO: nowISO,
      _optimistic: true,
    };

    setMessages((prev) => [...prev, optimistic]);
    setText("");

    try {
      const res = await sendMessage({
        sender: myRoll,
        receiver: activePeerRoll,
        message: msgText,
      });

      if (res?.status !== "success") {
        showToast(res?.message || "Send failed", "error");
        return;
      }

      await loadMessages();
    } catch (e) {
      console.error("[ChatWindow] sendMessage error", e);
      showToast(humanApiError(e), "error");
    }
  };

  if (!activePeerRoll) {
    return (
      <div className="chatMain">
        <div className="chatHeader">
          <div>
            <div className="chatTitle">Welcome to NEXUS</div>
            <div className="small">C++ Boost.Beast • MongoDB • REST</div>
          </div>
        </div>

        <div className="chatBody">
          <div className="emptyState">
            <div>
              <div className="emptyArt" />
              <div className="emptyTitle">Start chatting instantly</div>
              <div className="emptySub">
                Click <b>➕</b> in the sidebar and enter a roll number. Your chat history will show here.
              </div>
              <div style={{ marginTop: 14 }} className="pill">
                Tip: use unique roll numbers like <b>2302CS01</b>, <b>2302CS02</b>
              </div>
            </div>
          </div>
        </div>

        {toast && <Toast text={toast.text} variant={toast.variant} onClose={() => setToast(null)} />}
      </div>
    );
  }

  return (
    <div className="chatMain">
      <div className="chatHeader">
        <div>
          <div className="chatTitle">Chat with: {activePeerRoll}</div>
          <div className="small">Press Enter to send • Messages auto refresh</div>
        </div>
      </div>

      <div className="chatBody">
        {loading ? (
          <div className="emptySub" style={{ textAlign: "center", marginTop: 12 }}>
            Loading...
          </div>
        ) : null}

        {grouped.map((x, idx) =>
          x.type === "sep" ? (
            <div key={`sep-${idx}`} style={{ display: "flex", justifyContent: "center" }}>
              <div className="dateSep">{x.label}</div>
            </div>
          ) : (
            <MessageBubble
              key={x.m._id?.$oid || `m-${idx}`}
              me={myRoll}
              msg={x.m}
              showSender={true}
            />
          )
        )}

        <div ref={bottomRef} />
      </div>

      <div className="chatInputBar">
        <input
          className="input"
          value={text}
          onChange={(e) => setText(e.target.value)}
          placeholder="Type a message..."
          onKeyDown={(e) => e.key === "Enter" && onSend()}
        />
        <button className="btn" onClick={onSend}>
          Send
        </button>
      </div>

      {toast && <Toast text={toast.text} variant={toast.variant} onClose={() => setToast(null)} />}
    </div>
  );
}