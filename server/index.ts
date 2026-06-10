import "dotenv/config";
import express from 'express';
import ICMP from './routes/ICMP.js';
import cors from 'cors';
import cookieParser from 'cookie-parser';
import user from './routes/user.js'
import device from './routes/device.js'

const app = express();
app.use(express.json());
app.use(cookieParser());
const port = process.env.PORT;
app.use(cors(
    {
        origin: process.env.CLIENT_URL,
        credentials: true
    }
));
app.use("/icmp", ICMP);
app.use("/user", user);
app.use("/device", device);
app.listen(port, ()=>{
    console.log(`Server is running at localhost:${port}`);
})