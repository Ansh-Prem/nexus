// C:\Users\premh\Desktop\BOOST\nexus\frontend\src\components\MessageBubble.jsx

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

function dateFromObjectId(oid) {
  if (!oid || typeof oid !== "string" || oid.length < 8) return null;
  const seconds = parseInt(oid.slice(0, 8), 16);
  if (!Number.isFinite(seconds)) return null;
  const d = new Date(seconds * 1000);
  return isNaN(d.getTime()) ? null : d;
}

function pickBestDate(msg) {
  const candidates = [
    msg?._tsISO,
    msg?.timestamp,
    msg?.time,
    msg?.createdAt,
    msg?.updatedAt,
    msg?.sentAt,
    msg?.ts,
  ];

  for (const c of candidates) {
    const d = parseMongoDate(c);
    if (d) return d;
  }

  const oid = msg?._id?.$oid || msg?._id;
  return dateFromObjectId(oid);
}

function isSameDay(a, b) {
  return (
    a.getFullYear() === b.getFullYear() &&
    a.getMonth() === b.getMonth() &&
    a.getDate() === b.getDate()
  );
}

// ✅ Date + time, compact
function formatDateTimeFromMsg(msg) {
  const d = pickBestDate(msg);
  if (!d) return "—";

  const now = new Date();
  const time = d.toLocaleTimeString([], { hour: "2-digit", minute: "2-digit" });

  if (isSameDay(d, now)) return `Today • ${time}`;

  const date = d.toLocaleDateString([], { day: "2-digit", month: "short", year: "numeric" });
  return `${date} • ${time}`;
}

export default function MessageBubble({ me, msg, showSender = true }) {
  const sender = msg?.sender || msg?.from || "";
  const mine = !!me && sender === me;

  const text = msg?.message ?? msg?.text ?? msg?.body ?? "";

  return (
    <div className={`bubble-row ${mine ? "bubble-row--me" : "bubble-row--them"}`}>
      <div className={`bubble ${mine ? "mine" : "theirs"}`}>
        <div>{text}</div>

        <div className="bubbleTime">
          {!mine && showSender && sender ? `${sender} • ` : ""}
          {formatDateTimeFromMsg(msg)}
        </div>
      </div>
    </div>
  );
}