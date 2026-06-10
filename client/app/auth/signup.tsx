"use client";

import axios from "axios";
import { useState } from "react";

interface SignUpProps {
    onToggle: () => void;
    onSignUpSuccess: (email: string) => void;
}

export default function SignUp({ onToggle, onSignUpSuccess }: SignUpProps) {
    const [name, setName] = useState("");
    const [email, setEmail] = useState("");
    const [password, setPassword] = useState("");
    const [loading, setLoading] = useState(false);
    const [error, setError] = useState<string | null>(null);
    const [validationErrors, setValidationErrors] = useState<Record<string, string[]> | null>(null);

    const api = process.env.NEXT_PUBLIC_BASE_URL || "http://localhost:8000";

    const handleSignUp = async (e: React.FormEvent) => {
        e.preventDefault();
        setError(null);
        setValidationErrors(null);
        setLoading(true);

        try {
            const res = await axios.post(
                `${api}/user/signup`,
                { name, email, password },
                { withCredentials: true }
            );
            console.log("Signup success:", res.data);
            onSignUpSuccess(email);
        } catch (err: any) {
            console.error("Signup failure:", err);
            const data = err.response?.data;
            if (data?.errors) {
                setValidationErrors(data.errors);
            } else {
                setError(data?.message || "Something went wrong. Please try again.");
            }
        } finally {
            setLoading(false);
        }
    };

    return (
        <div className="w-full max-w-md rounded-3xl border border-white/10 bg-white/[0.03] backdrop-blur-md p-8 shadow-2xl">
            <div className="mb-6 text-center">
                <h2 className="text-3xl font-bold text-white tracking-tight">Create Account</h2>
                <p className="text-zinc-400 mt-2 text-sm">
                    Register to monitor your network devices with netScope.
                </p>
            </div>

            {error && (
                <div className="mb-6 rounded-xl border border-red-500/20 bg-red-500/10 p-4 text-sm text-red-400">
                    {error}
                </div>
            )}

            {validationErrors && (
                <div className="mb-6 rounded-xl border border-red-500/20 bg-red-500/10 p-4 text-sm text-red-400 space-y-1">
                    <p className="font-semibold mb-1">Please fix the following:</p>
                    {Object.entries(validationErrors).map(([field, messages]) => (
                        <div key={field} className="list-item ml-4">
                            <span className="capitalize font-medium">{field}</span>: {messages.join(", ")}
                        </div>
                    ))}
                </div>
            )}

            <form onSubmit={handleSignUp} className="space-y-5">
                <div>
                    <label className="block text-sm text-zinc-400 mb-2 font-medium">
                        Full Name
                    </label>
                    <input
                        type="text"
                        required
                        placeholder="John Doe"
                        value={name}
                        onChange={(e) => setName(e.target.value)}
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
                        placeholder="Min. 6 characters"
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
                    {loading ? "Creating account..." : "Sign Up"}
                </button>
            </form>

            <div className="mt-8 pt-6 border-t border-white/5 text-center">
                <p className="text-zinc-500 text-sm">
                    Already have an account?{" "}
                    <button
                        onClick={onToggle}
                        className="text-white hover:underline font-medium cursor-pointer"
                    >
                        Log In
                    </button>
                </p>
            </div>
        </div>
    );
}
