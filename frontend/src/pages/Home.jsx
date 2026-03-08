// src/pages/Home.jsx
import { useEffect, useState } from "react";
import Sidebar from "../components/Sidebar";
import ChatWindow from "../components/ChatWindow";
import { useAuth } from "../context/AuthContext";

export default function Home() {
  const { user } = useAuth();
  const myRoll = user?.rollNo || "";

  // Selected peer roll number (chat open with this user)
  const [activePeerRoll, setActivePeerRoll] = useState("");

  // When user changes (logout/login), reset active chat
  useEffect(() => {
    setActivePeerRoll("");
  }, [myRoll]);

  return (
    <div className="chatShell">
      <Sidebar
        activePeerRoll={activePeerRoll}
        onSelectPeer={(peerRoll) => setActivePeerRoll(peerRoll)}
      />

      <ChatWindow activePeerRoll={activePeerRoll} />
    </div>
  );
}