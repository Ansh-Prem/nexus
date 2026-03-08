import { useState } from "react";
import { useNavigate, Link } from "react-router-dom";
import { register as registerAPI } from "../services/api";
import { useTheme } from "../context/ThemeContext";

function humanApiError(e) {
  if (e?.isNetworkError || e?.message === "NETWORK_ERROR") {
    return "Backend not reachable (server down?)";
  }
  if (e?.status === 400) return e?.message || "Invalid input";
  if (e?.status === 409) return e?.message || "User already exists";
  if (e?.status >= 500) return "Backend error (5xx). Check server logs.";
  return e?.message || "Request failed";
}

export default function Register() {
  const [form, setForm] = useState({
    name: "",
    rollNo: "",
    email: "",
    phone: "",
    password: "",
  });

  const { dark, toggle } = useTheme();
  const navigate = useNavigate();

  const set = (k) => (e) => setForm((p) => ({ ...p, [k]: e.target.value }));

  const handle = async () => {
    const payload = {
      name: String(form.name || "").trim(),
      rollNo: String(form.rollNo || "").trim(),
      email: String(form.email || "").trim(),
      phone: String(form.phone || "").trim(),
      password: String(form.password || ""),
    };

    if (!payload.name || !payload.rollNo || !payload.email || !payload.phone || !payload.password) {
      alert("Fill all fields.");
      return;
    }

    try {
      const res = await registerAPI(payload);
      if (res?.status === "success") {
        alert("Registered! Now login.");
        navigate("/login");
      } else {
        alert(res?.message || "Register failed");
      }
    } catch (e) {
      console.error("[Register] error:", e);
      alert(humanApiError(e));
    }
  };

  return (
    <div className="authWrap">
      <div className="card authCard">
        <div style={{ display: "flex", justifyContent: "space-between", gap: 10 }}>
          <div>
            <div className="authTitle">Create Account</div>
            <div className="authSub">Roll-based registration</div>
          </div>
          <button className="btn secondary" onClick={toggle}>
            {dark ? "Light" : "Dark"}
          </button>
        </div>

        <div className="formRow">
          <input className="input" placeholder="Name" value={form.name} onChange={set("name")} />
        </div>

        <div className="row2">
          <div className="formRow">
            <input className="input" placeholder="Roll No" value={form.rollNo} onChange={set("rollNo")} />
          </div>
          <div className="formRow">
            <input className="input" placeholder="Phone" value={form.phone} onChange={set("phone")} />
          </div>
        </div>

        <div className="formRow">
          <input className="input" placeholder="Email" value={form.email} onChange={set("email")} />
        </div>

        <div className="formRow">
          <input
            className="input"
            type="password"
            placeholder="Password"
            value={form.password}
            onChange={set("password")}
          />
        </div>

        <div className="authActions">
          <button className="btn" onClick={handle}>Register</button>
          <Link className="btn secondary" to="/login">Back</Link>
        </div>

        <div style={{ marginTop: 12 }} className="muted">
          Tip: Use unique <b>rollNo</b>.
        </div>
      </div>
    </div>
  );
}