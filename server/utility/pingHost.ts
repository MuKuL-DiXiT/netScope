import { exec } from "child_process";
import { promisify } from "util";

const execAsync = promisify(exec);

export async function pingHost(domain: string): Promise<boolean> {
    try {
        await execAsync(`ping -c 4 ${domain}`);
        return true;
    } catch {
        return false;
    }
}