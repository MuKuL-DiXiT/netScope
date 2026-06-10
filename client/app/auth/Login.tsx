"use client";

import axios from "axios";
import { useState } from "react";

interface LoginProps {
    onToggle: () => void;
    onSuccess: () => void;
}

export default function Login({ onToggle, onSuccess }: LoginProps) {
    const [email, setEmail] = useState("");
    const [password, setPassword] = useState("");
    const [loading, setLoading] = useState(false);
    const [error, setError] = useState<string | null>(null);

    const api = process.env.NEXT_PUBLIC_BASE_URL || "http://localhost:8000";

    const handleLogin = async (e: React.FormEvent) => {
        e.preventDefault();
        setError(null);
        setLoading(true);

        try {
            const res = await axios.post(
                `${api}/user/login`,
                { email, password },
                { withCredentials: true }
            );
            console.log("Login success:", res.data);
            onSuccess();
        } catch (err: any) {
            console.error("Login failure:", err);
            const errMsg = err.response?.data?.message || "Something went wrong. Please try again.";
            setError(errMsg);
        } finally {
            setLoading(false);
        }
    };

    return (
        <div className="w-full max-w-md rounded-3xl border border-white/10 bg-white/[0.03] backdrop-blur-md p-8 shadow-2xl">
            <div className="mb-6 text-center">
                <h2 className="text-3xl font-bold text-white tracking-tight">Welcome Back</h2>
                <p className="text-zinc-400 mt-2 text-sm">
                    Enter your credentials to access your netScope account.
                </p>
            </div>

            {error && (
                <div className="mb-6 rounded-xl border border-red-500/20 bg-red-500/10 p-4 text-sm text-red-400">
                    {error}
                </div>
            )}

            <form onSubmit={handleLogin} className="space-y-5">
                <div>
                    <label className="block text-sm text-zinc-400 mb-2 font-medium">
                        Email Address
                    </label>
                    <input
                        type="email"
                        required
                        placeholder="you@example.com"
                        value={email}
                        onChange={(e) => setEmail(e.target.value)}
                        className="
                            w-full
                            rounded-2xl
                            bg-black
                            border
                            border-white/10
                            px-5
                            py-4
                            text-white
                            placeholder-zinc-600
                            outline-none
                            focus:border-white/30
                            transition
                        "
                    />
                </div>

                <div>
                    <label className="block text-sm text-zinc-400 mb-2 font-medium">
                        Password
                    </label>
                    <input
                        type="password"
                        required
                        placeholder="••••••••"
                        value={password}
                        onChange={(e) => setPassword(e.target.value)}
                        className="
                            w-full
                            rounded-2xl
                            bg-black
                            border
                            border-white/10
                            px-5
                            py-4
                            text-white
                            placeholder-zinc-600
                            outline-none
                            focus:border-white/30
                            transition
                        "
                    />
                </div>

                <button
                    type="submit"
                    disabled={loading}
                    className="
                        w-full
                        bg-white
                        text-black
                        py-4
                        rounded-2xl
                        font-semibold
                        hover:scale-[1.02]
                        active:scale-[0.98]
                        transition
                        disabled:opacity-50
                        disabled:hover:scale-100
                        cursor-pointer
                        shadow-lg
                    "
                >
                    {loading ? "Logging in..." : "Log In"}
                </button>
            </form>

            <div className="mt-8 pt-6 border-t border-white/5 text-center">
                <p className="text-zinc-500 text-sm">
                    Don't have an account?{" "}
                    <button
                        onClick={onToggle}
                        className="text-white hover:underline font-medium cursor-pointer"
                    >
                        Sign Up
                    </button>
                </p>
            </div>
        </div>
    );
}