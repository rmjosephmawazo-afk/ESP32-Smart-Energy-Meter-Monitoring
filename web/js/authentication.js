import {initializeApp} from "https://www.gstatic.com/firebasejs/10.12.5/firebase-app.js";
import {getAuth,createUserWithEmailAndPassword,signInWithEmailAndPassword,updateProfile,sendPasswordResetEmail,onAuthStateChanged} from "https://www.gstatic.com/firebasejs/10.12.5/firebase-auth.js";
import {firebaseConfig} from "./firebase-config.js";
const ready=firebaseConfig.apiKey!=="YOUR_FIREBASE_WEB_API_KEY";
const app=ready?initializeApp(firebaseConfig):null,auth=app?getAuth(app):null;
const msg=document.getElementById("message"),say=(s,ok=false)=>{if(msg){msg.textContent=s;msg.style.color=ok?"#55dca8":"#ff8998";}};
if(!ready)say("Setup required: add Firebase settings in js/firebase-config.js.");
const login=document.getElementById("login-form"),reg=document.getElementById("register-form");
if(login&&auth){
 onAuthStateChanged(auth,u=>{if(u)location.replace("dashboard.html");});
 login.addEventListener("submit",async e=>{e.preventDefault();say("Signing in…",true);try{await signInWithEmailAndPassword(auth,document.getElementById("email").value.trim(),document.getElementById("password").value);location.replace("dashboard.html");}catch(x){say(x.message);}});
 document.getElementById("show-password")?.addEventListener("change",e=>{document.getElementById("password").type=e.target.checked?"text":"password";});
 document.getElementById("forgot-password")?.addEventListener("click",async e=>{e.preventDefault();const email=document.getElementById("email").value.trim();if(!email)return say("Enter your email address first.");try{await sendPasswordResetEmail(auth,email);say("Password reset email sent.",true);}catch(x){say(x.message);}});
}
if(reg&&auth){
 reg.addEventListener("submit",async e=>{e.preventDefault();say("Creating account…",true);try{const c=await createUserWithEmailAndPassword(auth,document.getElementById("email").value.trim(),document.getElementById("password").value);await updateProfile(c.user,{displayName:document.getElementById("name").value.trim()});location.replace("dashboard.html");}catch(x){say(x.message);}});
}