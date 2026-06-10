"use client";

import { useState } from "react";
import { useRouter } from "next/navigation";
import Login from "./Login";
import SignUp from "./signup";
import Verify from "./verify";

type AuthView = "login" | "signup" | "verify";

export default function AuthPage() {
    const [view, setView] = useState<AuthView>("login");
    const [email, setEmail] = useState("");
    const router = useRouter();

    const handleAuthSuccess = () => {
        // Redirect to the ICMP diagnostics dashboard after login/verification
        router.push("/ICMP");
    };

    const handleSignUpSuccess = (signedUpEmail: string) => {
        setEmail(signedUpEmail);
        setView("verify");
    };

    return (
        <main className="min-h-screen bg-gradient-to-r from-black via-white/[0.08] to-black text-white flex items-center justify-center relative overflow-hidden px-4">
            
            {/* Glowing background light */}
            <div className="absolute top-1/2 left-1/2 -translate-x-1/2 -translate-y-1/2 w-[700px] h-[700px] rounded-full bg-white/[0.02] blur-3xl pointer-events-none" />

            <div className="relative z-10 w-full flex justify-center">
                {view === "login" && (
                    <Login
                        onToggle={() => setView("signup")}
                        onSuccess={handleAuthSuccess}
                    />
                )}

                {view === "signup" && (
                    <SignUp
                        onToggle={() => setView("login")}
                        onSignUpSuccess={handleSignUpSuccess}
                    />
                )}

                {view === "verify" && (
                    <Verify
                        email={email}
                        onSuccess={handleAuthSuccess}
                        onBack={() => setView("signup")}
                    />
                )}
            </div>
        </main>
    );
}
