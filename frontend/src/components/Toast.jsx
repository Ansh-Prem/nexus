// C:\Users\premh\Desktop\BOOST\nexus\frontend\src\components\Toast.jsx

import { useEffect } from "react";

/**
 * Toast
 * - supports variants: "info" | "success" | "error" | "warn"
 * - auto closes after timeout
 *
 * Usage:
 * <Toast text="Saved" variant="success" onClose={...} />
 */
export default function Toast({ text, onClose, ms = 2600, variant = "info" }) {
  useEffect(() => {
    const t = setTimeout(onClose, ms);
    return () => clearTimeout(t);
  }, [ms, onClose]);

  const v = variant || "info";

  return (
    <div className={`toast toast--${v}`} role="status" aria-live="polite">
      <span className="toast__dot" aria-hidden="true" />
      <span className="toast__text">{text}</span>

      <button className="toast__close" onClick={onClose} aria-label="Close">
        ✕
      </button>
    </div>
  );
}