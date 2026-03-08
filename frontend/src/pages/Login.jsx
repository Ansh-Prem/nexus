import { useState } from "react";
import { useNavigate, Link } from "react-router-dom";
import { login as loginAPI } from "../services/api";
import { useAuth } from "../context/AuthContext";
import { useTheme } from "../context/ThemeContext";

function humanApiError(e) {
  if (e?.isNetworkError || e?.message === "NETWORK_ERROR") {
    return "Backend not reachable (server down?)";
  }
  if (e?.status === 401) return e?.message || "Invalid credentials";
  if (e?.status === 403) return e?.message || "Forbidden";
  if (e?.status === 404) return "Endpoint not found (404). Check backend routes.";
  if (e?.status >= 500) return "Backend error (5xx). Check server logs.";
  return e?.message || "Request failed";
}

export default function Login() {
  const [rollNo, setRoll] = useState("");
  const [password, setPassword] = useState("");
  const { login } = useAuth();
  const { dark, toggle } = useTheme();
  const navigate = useNavigate();

  const handle = async () => {
    const payload = {
      rollNo: String(rollNo || "").trim(),
      password: String(password || ""),
    };

    if (!payload.rollNo || !payload.password) {
      alert("Enter rollNo and password.");
      return;
    }

    try {
      const res = await loginAPI(payload);
      console.log("[Login] response:", res);

      if (res?.status === "success" && res?.token) {
        login(res);
        navigate("/");
      } else {
        alert(res?.message || "Login failed");
      }
    } catch (e) {
      console.error("[Login] error:", e);
      alert(humanApiError(e));
    }
  };

  return (
    <div className="authWrap">
      <div className="card authCard">
        <div style={{ display: "flex", justifyContent: "space-between", gap: 10 }}>
          <div>
            <div className="authTitle">NEXUS Login</div>
            <div className="authSub">Login with Roll Number + Password</div>
          </div>
          <button className="btn secondary" onClick={toggle}>
            {dark ? "Light" : "Dark"}
          </button>
        </div>

        <div className="formRow">
          <input
            className="input"
            placeholder="Roll No"
            value={rollNo}
            onChange={(e) => setRoll(e.target.value)}
          />
        </div>

        <div className="formRow">
          <input
            className="input"
            type="password"
            placeholder="Password"
            value={password}
            onChange={(e) => setPassword(e.target.value)}
          />
        </div>

        <div className="authActions">
          <button className="btn" onClick={handle}>Login</button>
          <Link className="btn secondary" to="/register">Register</Link>
        </div>

        <div style={{ marginTop: 12 }} className="muted">
          Backend: <code>http://localhost:8080</code>
        </div>
      </div>
    </div>
  );
}