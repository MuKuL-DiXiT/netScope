import { Router } from "express";
import { userCreation } from "../controllers/User.js"



const router = Router();

router.post("/create", userCreation);
export default router;