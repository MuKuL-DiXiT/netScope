import { Router } from "express";
import { signUp, verifyOTP, login, logout, deleteAccount } from "../controllers/User.js";
import { validateBody, signUpSchema, checkExistingUser, verifyOTPSchema, loginSchema } from "../middlewares/validate.js";
import { authenticator } from "../middlewares/authenticator.js";

const router = Router();

router.post("/signup", validateBody(signUpSchema), checkExistingUser, signUp);
router.post("/verify-otp", validateBody(verifyOTPSchema), verifyOTP);
router.post("/login", validateBody(loginSchema), login);
router.post("/logout", authenticator, logout);
router.delete("/delete", authenticator, deleteAccount);

export default router;