"use client";
import Image from "next/image";
import Navbar from "./Navbar";
export default function Home() {
    return (
        <main className="min-h-screen bg-black text-white overflow-hidden">
            <Navbar />
            <section className="relative px-6 pt-12">

                <p className="text-zinc-500 uppercase tracking-[0.3em] text-xs mb-6 text-center">
                    Advanced Network Intelligence
                </p>

                <div className="flex flex-col md:flex-row md:items-center justify-around text-center  gap-8">
                    <div className="md:w-2/3 flex flex-col items-center">
                        <h1 className="text-6xl md:text-7xl font-bold max-w-5xl leading-tight">
                            Monitor Your Entire Network Infrastructure
                        </h1>

                        <p className="text-zinc-400 mt-8 max-w-2xl text-lg leading-relaxed">
                            Real-time monitoring, intelligent traffic analysis,
                            anomaly detection, and enterprise-grade network visibility
                            powered by modern infrastructure tooling.
                        </p>

                        <div className="flex gap-6 mt-10">
                            <button className="bg-white text-black px-6 py-3 rounded-full font-medium hover:scale-105 transition">
                                Get Started
                            </button>

                            <button className="border border-white/20 px-6 py-3 rounded-full hover:bg-white/5 transition">
                                Live Demo
                            </button>
                        </div>
                    </div>

                    <div className="md:w-1/3 flex justify-center min-h-128 translate-x-1/5 rounded-4xl shadow-2xl shadow-amber-100 bg-white/20">
                        <Image src='/assets/hero_image.png' alt="" fill className="shadow-xl shadow-mauve-900 rounded-4xl object-cover" />
                    </div>
                </div>
            </section>

            <section className="grid grid-cols-1 md:grid-cols-3 gap-6 px-8 mt-32 pb-24">

                <div className="bg-zinc-900 border border-white/10 rounded-3xl p-6 hover:-translate-y-2 transition duration-300">
                    <div className="w-3 h-3 rounded-full bg-green-400 mb-4"></div>

                    <h2 className="text-xl font-semibold mb-3">
                        Live Monitoring
                    </h2>

                    <p className="text-zinc-400 leading-relaxed">
                        Track devices, servers, and endpoints in real time
                        with low-latency infrastructure visibility.
                    </p>
                </div>

                <div className="bg-zinc-900 border border-white/10 rounded-3xl p-6 hover:-translate-y-2 transition duration-300">
                    <div className="w-3 h-3 rounded-full bg-blue-400 mb-4"></div>

                    <h2 className="text-xl font-semibold mb-3">
                        Traffic Analytics
                    </h2>

                    <p className="text-zinc-400 leading-relaxed">
                        Analyze traffic flow, packet behavior, and bandwidth
                        consumption across distributed systems.
                    </p>
                </div>

                <div className="bg-zinc-900 border border-white/10 rounded-3xl p-6 hover:-translate-y-2 transition duration-300">
                    <div className="w-3 h-3 rounded-full bg-red-400 mb-4"></div>

                    <h2 className="text-xl font-semibold mb-3">
                        Threat Detection
                    </h2>

                    <p className="text-zinc-400 leading-relaxed">
                        Detect anomalies, suspicious activity, and infrastructure
                        failures before they impact operations.
                    </p>
                </div>

            </section>
        </main>
    );
}