"use client";
import Image from "next/image";
import Navbar from "./Navbar";
export default function Home() {
    return (
        <main className="min-h-screen bg-gradient-to-r from-black via-white/10 to-black text-white overflow-hidden">
            <Navbar />
            <section className="relative px-6 pt-12">

                <p className="text-zinc-500 uppercase tracking-[0.3em] text-xs mb-6 text-center">
                    Advanced Network Intelligence
                </p>

                <div className="flex flex-col md:flex-row md:items-center gap-8">
                    <div className="md:w-2/3 flex text-left flex-col md:pl-24 items-center">
                        <h1 className="text-3xl md:text-6xl font-bold max-w-5xl leading-tight">
                            Monitor Your Entire Network Infrastructure
                        </h1>

                        <p className="text-zinc-400 mt-8 text-lg leading-relaxed">
                            Real-time monitoring, intelligent traffic analysis,
                            anomaly detection, and enterprise-grade network visibility
                            powered by modern infrastructure tooling.
                        </p>

                        <div className="w-full flex justify-start gap-24 mt-10">
                            <div className="bg-white text-black px-6 py-3 rounded-full font-medium hover:scale-105 transition">
                                Get Started
                            </div>

                            <div className="border border-white/20 px-6 py-3 rounded-full hover:bg-white/5 transition">
                                Live Demo
                            </div>
                        </div>
                    </div>

                    <div className="md:w-1/3 flex justify-center min-h-128 translate-x-1/5 rounded-4xl border border-gray-600 bg-white/20">
                        <Image src='/assets/hero_image.png' alt="" fill className="rounded-4xl object-cover" />
                    </div>
                </div>
            </section>
        </main>
    );
}