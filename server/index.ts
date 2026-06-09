import "dotenv/config";
import express from 'express';
import ICMP from './routes/ICMP.js';
import cors from 'cors';
import user from './routes/user.js'
import device from './routes/device.js'

const app = express();
app.use(express.json());
const port = process.env.PORT;
app.use(cors());
app.use("/icmp", ICMP);
app.use("/user", user);
app.use("/device", device);
app.listen(port, ()=>{
    console.log(`Server is running at localhost:${port}`);
})