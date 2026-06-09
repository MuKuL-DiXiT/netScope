export default function AddDevice(){
    const api:String = process.env.NEXT_PUBLIC_API_URL || "http://localhost:8000";
    const addDevice = async () => {
        try{
            const res = await fetch(`${api}/addDevice/`);
        }catch(err:any){
            console.log(err.message);
        }
    }
}