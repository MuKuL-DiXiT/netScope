"use client";

import axios from "axios";
import { useState } from "react";

interface VerifyProps {
    email: string;
    onSuccess: () => void;
    onBack: () => void;
}

export default function Verify({ email, onSuccess, onBack }: VerifyProps) {
    const [otp, setOtp] = useState("");
    const [loading, setLoading] = useState(false);
    const [error, setError] = useState<string | null>(null);

    const api = process.env.NEXT_PUBLIC_BASE_URL || "http://localhost:8000";

    const handleVerify = async (e: React.FormEvent) => {
        e.preventDefault();
        setError(null);
        setLoading(true);

        try {
            const res = await axios.post(
                `${api}/user/verify-otp`,
                { email, otp },
                { withCredentials: true }
            );
            console.log("Verification success:", res.data);
            onSuccess();
        } catch (err: any) {
            console.error("Verification failure:", err);
            const errMsg = err.response?.data?.message || "Invalid or expired OTP. Please try again.";
            setError(errMsg);
        } finally {
            setLoading(false);
        }
    };

    return (
        <div className="w-full max-w-md rounded-3xl border border-white/10 bg-white/[0.03] backdrop-blur-md p-8 shadow-2xl">
            <div className="mb-6 text-center">
                <h2 className="text-3xl font-bold text-white tracking-tight">Verify Email</h2>
                <p className="text-zinc-400 mt-2 text-sm leading-relaxed">
                    We sent a 6-digit verification code to <br />
                    <span className="text-white font-medium">{email}</span>.
                </p>
            </div>

            {error && (
                <div className="mb-6 rounded-xl border border-red-500/20 bg-red-500/10 p-4 text-sm text-red-400">
                    {error}
                </div>
            )}

            <form onSubmit={handleVerify} className="space-y-6">
                <div>
                    <label className="block text-sm text-zinc-400 mb-2 text-center font-medium">
                        Verification Code (OTP)
                    </label>
                    <input
                        type="text"
                        required
                        maxLength={6}
                        pattern="[0-9]{6}"
                        placeholder="123456"
                        value={otp}
                        onChange={(e) => setOtp(e.target.value.replace(/\D/g, ""))}
                        className="
                            w-full
                            rounded-2xl
                            bg-black
                            border
                            border-white/10
                            px-5
                            py-4
                            text-center
                            text-2xl
                            font-bold
                            tracking-[0.2em]
                            text-white
                            placeholder-zinc-700
                            outline-none
                            focus:border-white/30
                            transition
                        "
                    />
                </div>

                <button
                    type="submit"
                    disabled={loading || otp.length !== 6}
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
                    {loading ? "Verifying..." : "Verify Code"}
                </button>
            </form>

            <div className="mt-8 pt-6 border-t border-white/5 text-center">
                <button
                    onClick={onBack}
                    className="text-zinc-400 hover:text-white text-sm hover:underline font-medium cursor-pointer"
                >
                    ← Back to signup
                </button>
            </div>
        </div>
    );
}
