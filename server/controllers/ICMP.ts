import type { Request, Response } from "express";
import {exec} from 'child_process';
import { promisify } from "util";

const execAsync = promisify(exec);
function parsePingResult(result: string) {

    const packetLoss =
        result.match(/([\d.]+)% packet loss/)?.[1];

    const stats =
        result.match(/=\s*([\d.]+)\/([\d.]+)\/([\d.]+)\/([\d.]+)/);

    const rttMatches =
        [...result.matchAll(/time=([\d.]+)/g)];

    const rtt = rttMatches.map(match => Number(match[1]));

    return {
        minRTT: stats ? Number(stats[1]) : null,
        avgRTT: stats ? Number(stats[2]) : null,
        maxRTT: stats ? Number(stats[3]) : null,
        stddev_in_RT: stats ? Number(stats[4]) : null,
        packetLoss: packetLoss ? Number(packetLoss) : null,
        rtt
    };
}
export default async function ping(req:Request, res:Response){
    try{
        const {domain} = req.body;
    if(!domain){
        return res.status(400).json({
            success:false,
            message:"domain not found"
        });
    }
    const {stdout} = await execAsync(`ping -c 4 ${domain}`);
    console.log(stdout);
    const results = parsePingResult(stdout);
    return res.status(200).json({
        success:true,
        pingable:true,
        result: results
    });
    }
    catch(err:any){
        return res.json({
            success:true,
            pingable:false,
            message:"Either the Domain is invalid or unreachable",
            output:err.stderr || err.message
        })
    }
}