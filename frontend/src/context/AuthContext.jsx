// C:\Users\premh\Desktop\BOOST\nexus\frontend\src\context\AuthContext.jsx

import { createContext, useContext, useMemo, useState } from "react";

const AuthContext = createContext(null);

function normalizeUserFromPayload(payload) {
  if (!payload) return null;

  // backend: { status, token, user:{...} }
  const u = payload.user ? payload.user : payload;

  const rollNo =
    u.rollNo ||
    u.rollno ||
    u.roll ||
    payload.rollNo ||
    payload.rollno ||
    payload.roll ||
    "";

  const token = payload.token || u.token || "";

  return {
    ...u,
    rollNo,
    token,
  };
}

export function AuthProvider({ children }) {
  const [user, setUser] = useState(() => {
    try {
      const savedRaw = localStorage.getItem("user");
      if (!savedRaw) return null;

      const saved = JSON.parse(savedRaw);

      // ✅ IMPORTANT: do NOT steal token from localStorage "token"
      // If saved user has no token, force relogin (prevents 403 mismatch)
      if (!saved?.token || !saved?.rollNo) {
        localStorage.removeItem("user");
        localStorage.removeItem("token");
        return null;
      }

      return saved;
    } catch {
      localStorage.removeItem("user");
      localStorage.removeItem("token");
      return null;
    }
  });

  const token = useMemo(() => user?.token || "", [user]);

  const login = (payload) => {
    const normalized = normalizeUserFromPayload(payload);

    if (!normalized?.token || !normalized?.rollNo) {
      console.error("[AuthContext] Missing token/rollNo in login payload:", payload);
      return;
    }

    // ✅ store ONE consistent truth
    localStorage.setItem("user", JSON.stringify(normalized));
    localStorage.setItem("token", normalized.token); // keep for compatibility
    setUser(normalized);
  };

  const logout = () => {
    localStorage.removeItem("user");
    localStorage.removeItem("token");
    setUser(null);
  };

  return (
    <AuthContext.Provider value={{ user, token, login, logout }}>
      {children}
    </AuthContext.Provider>
  );
}

export function useAuth() {
  const ctx = useContext(AuthContext);
  if (!ctx) throw new Error("useAuth must be used inside <AuthProvider>");
  return ctx;
}