"use client";

import { useState } from "react";

export default function ICMPClient() {
    const [domain, setDomain] = useState("");
    const [loading, setLoading] = useState(false);
    const [output, setOutput] = useState<Record<string, unknown> | null>(null);

    const API_URL =
        process.env.NEXT_PUBLIC_API_URL || "http://localhost:8000";

    const handlePing = async () => {
        try {
            setLoading(true);

            const res = await fetch(`${API_URL}/icmp/ping`, {
                method: "POST",
                headers: {
                    "Content-Type": "application/json",
                },
                body: JSON.stringify({
                    domain,
                }),
            });

            if (!res.ok) {
                throw new Error("Request failed");
            }

            const data = await res.json();
            setOutput(data);
        } catch (err) {
            setOutput({
                error: "Failed to connect to backend",
            });
        } finally {
            setLoading(false);
        }
    };

    const handleTraceroute = async () => {
        try {
            setLoading(true);

            const res = await fetch(`${API_URL}/icmp/traceroute`, {
                method: "POST",
                headers: {
                    "Content-Type": "application/json",
                },
                body: JSON.stringify({
                    domain,
                }),
            });

            if (!res.ok) {
                throw new Error("Request failed");
            }

            const data = await res.json();
            setOutput(data);
        } catch (err) {
            setOutput({
                error: "Failed to connect to backend",
            });
        } finally {
            setLoading(false);
        }
    };

    return (
        <div className="max-w-6xl mx-auto px-6 py-10">
            <div className="rounded-3xl border border-white/10 bg-white/[0.03] backdrop-blur-md p-8">
                <h1 className="text-4xl md:text-5xl font-bold text-white">
                    ICMP Network Diagnostics
                </h1>

                <p className="text-zinc-400 mt-4">
                    Perform ping and traceroute operations to monitor latency,
                    packet loss, and route information.
                </p>

                <div className="mt-8">
                    <label className="block text-sm text-zinc-400 mb-3">
                        Domain or IP Address
                    </label>

                    <input
                        type="text"
                        value={domain}
                        onChange={(e) => setDomain(e.target.value)}
                        placeholder="google.com"
                        className="
                            w-full
                            rounded-2xl
                            bg-black
                            border
                            border-white/10
                            px-5
                            py-4
                            text-white
                            outline-none
                            focus:border-white/30
                        "
                    />
                </div>

                <div className="flex gap-4 mt-6">
                    <button
                        onClick={handlePing}
                        disabled={loading || !domain.trim()}
                        className="
                            bg-white
                            text-black
                            px-6
                            py-3
                            rounded-full
                            font-medium
                            hover:scale-105
                            transition
                            disabled:opacity-50
                            disabled:hover:scale-100
                        "
                    >
                        Ping
                    </button>

                    <button
                        onClick={handleTraceroute}
                        disabled={loading || !domain.trim()}
                        className="
                            border
                            border-white/20
                            px-6
                            py-3
                            rounded-full
                            text-white
                            hover:bg-white/5
                            transition
                            disabled:opacity-50
                        "
                    >
                        Traceroute
                    </button>
                </div>
            </div>

            <div className="mt-8 rounded-3xl overflow-hidden border border-white/10 bg-black">
                <div className="border-b border-white/10 px-5 py-3 text-zinc-400 font-medium">
                    Terminal Output
                </div>

                <pre
                    className="
                        p-6
                        min-h-[450px]
                        overflow-auto
                        whitespace-pre-wrap
                        break-words
                        font-mono
                        text-green-400
                        text-sm
                    "
                >
                    {loading
                        ? "$ Running command...\n"
                        : output
                        ? JSON.stringify(output, null, 2)
                        : "$ Awaiting command...\n"}
                </pre>
            </div>
        </div>
    );
}