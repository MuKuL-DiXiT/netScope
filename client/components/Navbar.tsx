"use client";
export default function Navbar(){
    return(
    <nav className="w-full flex items-center justify-between px-8 py-6 border-b border-white/10">
        <h1 className="text-2xl font-bold tracking-wide">
          Net Scope
        </h1>

        <div className="flex gap-8 text-sm text-zinc-400">
          <button className="hover:text-white transition">
            Features
          </button>

          <button className="hover:text-white transition">
            Monitoring
          </button>

          <button className="hover:text-white transition">
            Analytics
          </button>
        </div>
      </nav>
    );
}