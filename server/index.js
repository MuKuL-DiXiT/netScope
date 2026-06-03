import dotenv from 'dotenv';
import express from 'express';
import cors from 'cors';
dotenv.config();
const app = express();
app.use(cors());
const port = process.env.PORT;
app.listen(port, () => {
    console.log(`Server is running at localhost:${port}`);
});
//# sourceMappingURL=index.js.map