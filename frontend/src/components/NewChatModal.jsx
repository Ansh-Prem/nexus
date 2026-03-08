// C:\Users\premh\Desktop\BOOST\nexus\frontend\src\components\NewChatModal.jsx

import { useState } from "react";
import { useAuth } from "../context/AuthContext";
import { startChat } from "../services/api";

function isLikelyOfflineError(err) {
  const msg = String(err?.message || err || "");
  return (
    msg.includes("Failed to fetch") ||
    msg.includes("ERR_CONNECTION_REFUSED") ||
    msg.includes("NetworkError") ||
    msg.includes("Load failed")
  );
}

export default function NewChatModal({ onClose, onCreated, onNotify }) {
  const { user, token } = useAuth();
  const myRoll = user?.rollNo;

  const [roll, setRoll] = useState("");
  const [busy, setBusy] = useState(false);

  const notify = (text, variant = "info") => {
    if (typeof onNotify === "function") onNotify(text, variant);
  };

  const doStart = async () => {
    const receiverRoll = roll.trim();
    if (!receiverRoll) {
      notify("Enter receiver roll number", "warn");
      return;
    }

    if (!myRoll) {
      notify("You are not logged in (rollNo missing). Login again.", "error");
      console.error("[NewChatModal] myRoll is undefined. user=", user);
      return;
    }

    if (!token) {
      notify("Token missing. Please login again.", "error");
      console.error("[NewChatModal] token missing. localStorage token=", localStorage.getItem("token"));
      return;
    }

    if (receiverRoll === myRoll) {
      notify("You cannot start chat with yourself 😄", "warn");
      return;
    }

    setBusy(true);

    try {
      const data = await startChat(myRoll, receiverRoll);

      // If backend returned non-json or fetch was weird, `data` may be undefined
      if (!data) {
        notify("Start chat failed (empty response).", "error");
        return;
      }

      if (data?.status !== "success") {
        // common case: backend returns {status:"error", message:"..."}
        notify(data?.message || "Start chat failed", "error");
        console.error("[NewChatModal] start-chat failed:", data);
        return;
      }

      notify(`Chat started with ${receiverRoll}`, "success");
      onCreated(receiverRoll);
    } catch (e) {
      console.error("[NewChatModal] startChat exception:", e);

      if (isLikelyOfflineError(e)) {
        notify("Backend not reachable (server down?)", "error");
      } else {
        notify("Start chat failed due to a network/API error", "error");
      }
    } finally {
      setBusy(false);
    }
  };

  return (
    <div className="modalBackdrop" onMouseDown={onClose}>
      <div className="modal" onMouseDown={(e) => e.stopPropagation()}>
        <div className="modalTitle">Start New Chat</div>
        <div className="modalSub">Enter receiver roll number</div>

        <div className="formRow">
          <input
            className="input"
            value={roll}
            onChange={(e) => setRoll(e.target.value)}
            placeholder="Receiver RollNo"
            onKeyDown={(e) => e.key === "Enter" && doStart()}
          />
        </div>

        <div className="modalActions">
          <button className="btn secondary" onClick={onClose} disabled={busy}>
            Cancel
          </button>
          <button className="btn" onClick={doStart} disabled={busy}>
            {busy ? "Starting..." : "Start"}
          </button>
        </div>
      </div>
    </div>
  );
}