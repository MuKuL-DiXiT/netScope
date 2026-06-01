import dotenv from 'dotenv';
import express from 'express';
import ICMP from './routes/ICMP.js';
dotenv.config();
const app = express();
app.use(express.json());
const port = process.env.PORT;
app.use("/icmp", ICMP);
app.listen(port, ()=>{
    console.log(`Server is running at localhost:${port}`);
})