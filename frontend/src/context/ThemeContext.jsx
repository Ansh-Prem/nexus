import { createContext, useContext, useEffect, useState } from "react";
import "../styles/light.css";
import "../styles/dark.css";

const ThemeContext = createContext();

export function ThemeProvider({ children }) {
  const [dark, setDark] = useState(false);
  const toggle = () => setDark((p) => !p);

  useEffect(() => {
    document.body.style.background = "var(--bg)";
    document.body.style.color = "var(--text)";
  }, [dark]);

  return (
    <ThemeContext.Provider value={{ dark, toggle }}>
      <div className={dark ? "dark appBg" : "light appBg"}>{children}</div>
    </ThemeContext.Provider>
  );
}

export const useTheme = () => useContext(ThemeContext);