import nodemailer from "nodemailer";

export async function sendOTPEmail(email: string, otp: string): Promise<boolean> {
    const emailUser = process.env.EMAIL_USER;
    const emailPass = process.env.EMAIL_PASS;

    console.log(`[OTP Verification] Generated OTP for ${email}: ${otp}`);

    if (!emailPass) {
        console.warn("[OTP Verification] EMAIL_PASS environment variable is not set. Skipping real email send.");
        return false;
    }

    try {
        const transporter = nodemailer.createTransport({
            service: "gmail",
            auth: {
                user: emailUser,
                pass: emailPass,
            },
        });

        const mailOptions = {
            from: `"netScope Auth" <${emailUser}>`,
            to: email,
            subject: "Verify Your Email - netScope One-Time Password",
            html: `
                <div style="font-family: Arial, sans-serif; max-width: 600px; margin: auto; padding: 20px; border: 1px solid #ddd; border-radius: 8px;">
                    <h2 style="color: #4F46E5; text-align: center;">netScope Account Verification</h2>
                    <p>Hello,</p>
                    <p>Thank you for signing up on netScope. Please use the following One-Time Password (OTP) to verify your email address:</p>
                    <div style="text-align: center; margin: 30px 0;">
                        <span style="font-size: 32px; font-weight: bold; letter-spacing: 5px; color: #111827; background-color: #F3F4F6; padding: 10px 20px; border-radius: 4px; border: 1px solid #E5E7EB;">
                            ${otp}
                        </span>
                    </div>
                    <p style="color: #6B7280; font-size: 14px;">This OTP is valid for 10 minutes. If you did not request this, please ignore this email.</p>
                    <hr style="border: 0; border-top: 1px solid #E5E7EB; margin: 20px 0;" />
                    <p style="color: #9CA3AF; font-size: 12px; text-align: center;">netScope Security Team</p>
                </div>
            `,
        };

        await transporter.sendMail(mailOptions);
        console.log(`[OTP Verification] Successfully sent verification email to ${email}`);
        return true;
    } catch (error: any) {
        console.error(`[OTP Verification] Failed to send verification email to ${email}:`, error.message);
        return false;
    }
}
