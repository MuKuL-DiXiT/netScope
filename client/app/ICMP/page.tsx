import ICMPClient from "./ICMPClient";

export default function ICMP() {
    return (
        <main className="min-h-screen bg-gradient-to-r from-black via-white/[0.08] to-black text-white overflow-hidden">
            <section className="relative px-6 py-16">
                <div className="max-w-6xl mx-auto">
                    <p className="text-zinc-500 uppercase tracking-[0.3em] text-xs mb-6">
                        Network Diagnostics
                    </p>

                    <h1 className="text-4xl md:text-6xl font-bold max-w-4xl leading-tight">
                        Monitor Connectivity Across Your Network
                    </h1>

                    <p className="text-zinc-400 mt-6 text-lg max-w-3xl leading-relaxed">
                        Run ICMP diagnostics, analyze latency, inspect routing
                        paths, and troubleshoot connectivity issues through a
                        modern monitoring interface.
                    </p>

                    <div className="mt-12">
                        <ICMPClient />
                    </div>
                </div>

                <div className="absolute top-40 left-1/2 -translate-x-1/2 w-[900px] h-[900px] rounded-full bg-white/[0.03] blur-3xl pointer-events-none" />
            </section>
        </main>
    );
}