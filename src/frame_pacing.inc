// Platform changes only live for the foreground render session. Keep GD's
// saved video options and the launcher's preferences intact.
#ifdef GEODE_IS_ANDROID
struct AndroidFrames {
    EGLDisplay display=EGL_NO_DISPLAY;
    EGLSurface surface=EGL_NO_SURFACE;
    EGLContext context=EGL_NO_CONTEXT;
    bool swapChanged=false,surfaceHint=false;
    int requested=0,previousLimit=0;
    int refreshPasses=0;
    jweak limitOwner=nullptr;

    // The Geode launcher has an optional Java limiter independent of Cocos.
    // Only use its public rate setter if its exact old value can be restored.
    // All lookups are optional, including on old launchers and Android < 11.
    struct View {
        JNIEnv* env;
        bool failed(){
            if(!env->ExceptionCheck())return false;
            env->ExceptionClear();return true;
        }
        jmethodID method(jobject obj,const char* name,const char* signature){
            if(!obj)return nullptr;
            auto type=env->GetObjectClass(obj);
            if(failed()||!type)return nullptr;
            auto id=env->GetMethodID(type,name,signature);
            return failed()?nullptr:id;
        }
        jobject get(jobject obj,const char* name,const char* signature){
            auto id=method(obj,name,signature);
            if(!id)return nullptr;
            auto result=env->CallObjectMethod(obj,id);
            return failed()?nullptr:result;
        }
        jobject field(jobject obj,const char* name,const char* signature){
            if(!obj)return nullptr;
            auto type=env->GetObjectClass(obj);
            if(failed()||!type)return nullptr;
            auto id=env->GetFieldID(type,name,signature);
            if(failed()||!id)return nullptr;
            auto result=env->GetObjectField(obj,id);
            return failed()?nullptr:result;
        }
        jobject current(){
            auto type=env->FindClass("org/cocos2dx/lib/Cocos2dxGLSurfaceView");
            if(failed()||!type)return nullptr;
            auto id=env->GetStaticFieldID(type,"cocos2dxGLSurfaceView","Lorg/cocos2dx/lib/Cocos2dxGLSurfaceView;");
            if(failed()||!id)return nullptr;
            auto result=env->GetStaticObjectField(type,id);
            return failed()?nullptr:result;
        }
    };
    void releaseOwner(JNIEnv* env){
        if(limitOwner)env->DeleteWeakGlobalRef(limitOwner);
        limitOwner=nullptr;previousLimit=0;
    }
    void limiter(View& v,jobject renderer,int fps){
        auto env=v.env;
        if(limitOwner&&!env->IsSameObject(limitOwner,renderer))releaseOwner(env);
        auto boxed=v.field(renderer,"mAnimationInterval","Ljava/lang/Long;");
        auto read=v.method(boxed,"longValue","()J");
        if(!read)return;
        auto ns=env->CallLongMethod(boxed,read);
        if(v.failed()||ns<=0)return;
        auto set=v.method(renderer,"limitFrameRate","(I)V");
        if(!set)return;
        constexpr int ceiling=1000;
        if(limitOwner){
            if(ns!=1000000000LL/ceiling)releaseOwner(env);
            else if(fps==0){
                env->CallVoidMethod(renderer,set,jint(previousLimit));
                if(!v.failed())releaseOwner(env);
                return;
            }else return;
        }
        if(!fps)return;
        int old=int(std::llround(1e9/double(ns)));
        if(old<=0||old>=ceiling||1000000000LL/old!=ns)return;
        limitOwner=env->NewWeakGlobalRef(renderer);
        if(v.failed()||!limitOwner)return;
        previousLimit=old;
        env->CallVoidMethod(renderer,set,jint(ceiling));
        if(v.failed())releaseOwner(env);
    }
    void launcher(int fps){
        auto vm=JniHelper::getJavaVM();
        JNIEnv* env=nullptr;
        if(!vm||vm->GetEnv(reinterpret_cast<void**>(&env),JNI_VERSION_1_6)!=JNI_OK||!env||env->ExceptionCheck())return;
        if(env->PushLocalFrame(32)<0){env->ExceptionClear();return;}
        View v{env};
        if(auto view=v.current()){
            auto renderer=v.field(view,"cocos2dxRenderer","Lorg/cocos2dx/lib/Cocos2dxRenderer;");
            if(renderer)limiter(v,renderer,fps);
            auto holder=v.get(view,"getHolder","()Landroid/view/SurfaceHolder;");
            auto target=v.get(holder,"getSurface","()Landroid/view/Surface;");
            auto set=v.method(target,"setFrameRate","(FI)V");
            if(set&&(fps||surfaceHint)){
                // Keep a high-refresh surface during a low-FPS menu or attempt.
                // The monotonic pacer handles the lower cap immediately.
                env->CallVoidMethod(target,set,jfloat(fps?std::max(120,fps):0),jint(0));
                if(!v.failed())surfaceHint=fps!=0;
                if(!fps){
                    // Restore the launcher's own highest-refresh preference.
                    auto enabled=v.method(renderer,"getSetFrameRate","()Z");
                    bool wanted=enabled&&env->CallBooleanMethod(renderer,enabled);
                    if(!v.failed()&&wanted)if(auto update=v.method(view,"updateRefreshRate","()V")){
                        env->CallVoidMethod(view,update);v.failed();
                    }
                }
            }
        }
        env->PopLocalFrame(nullptr);
    }
    void apply(double step){
        int fps=step>0?int(std::lround(1./step)):0;
        if(!fps&&!requested&&!limitOwner&&!surfaceHint&&!swapChanged)return;
        auto d=eglGetCurrentDisplay();auto s=eglGetCurrentSurface(EGL_DRAW);auto c=eglGetCurrentContext();
        bool changed=d!=display||s!=surface||c!=context;
        if(changed){display=d;surface=s;context=c;swapChanged=false;}
        if(changed||requested!=fps)refreshPasses=fps?3:1;
        if(refreshPasses||(!fps&&(limitOwner||surfaceHint))){
            launcher(fps);
            if(refreshPasses)--refreshPasses;
        }
        requested=fps;
        if(d==EGL_NO_DISPLAY||s==EGL_NO_SURFACE||c==EGL_NO_CONTEXT)return;
        if(fps){
            // EGL clamps this request to the range supported by this surface.
            if(eglSwapInterval(d,0)==EGL_TRUE)swapChanged=true;
        }else if(swapChanged&&eglSwapInterval(d,1)==EGL_TRUE)swapChanged=false;
    }
} frameDevice;
#elif defined(GEODE_IS_WINDOWS)
struct WindowsFrames {
    HGLRC context=nullptr;
    int savedSwap=0,savedVsync=-1;
    bool saved=false;
    void apply(double step){
        bool manual=lab.cfg.enabled[hx::Vsync]&&!CCDirector::sharedDirector()->isPaused();
        bool control=step>0||manual;
        if(!control&&!saved&&savedVsync<0)return;
        auto active=wglGetCurrentContext();
        if(!active)return;
        if(context!=active){context=active;saved=false;}
        using SetSwap=BOOL(WINAPI*)(int);
        using GetSwap=int(WINAPI*)();
        auto setSwap=reinterpret_cast<SetSwap>(wglGetProcAddress("wglSwapIntervalEXT"));
        auto getSwap=reinterpret_cast<GetSwap>(wglGetProcAddress("wglGetSwapIntervalEXT"));
        auto callable=[](auto proc){
            auto address=reinterpret_cast<std::uintptr_t>(proc);
            return address>3&&address!=std::numeric_limits<std::uintptr_t>::max();
        };
        bool supported=callable(setSwap)&&callable(getSwap);
        if(supported&&control&&!saved){savedSwap=getSwap();saved=true;}
        int wanted=manual&&lab.opt(hx::Vsync).yes("on",true)?1:0;
        if(auto app=CCApplication::sharedApplication()){
            bool sync=app->getVerticalSyncEnabled();
            if(control&&savedVsync<0)savedVsync=int(sync);
            int desired=control?wanted:savedVsync;
            if(desired>=0&&desired!=int(sync))app->toggleVerticalSync(desired!=0);
            if(!control)savedVsync=-1;
        }
        if(supported&&saved){
            int desired=control?wanted:savedSwap;
            if(getSwap()!=desired)setSwap(desired);
            if(!control)saved=false;
        }
    }
} frameDevice;
#endif

hx::FramePacer framePacer;
bool lastGameplayRate=false;
std::string measuredRate(){
    return hx::decimal(lab.frames.rate,int(lab.opt(hx::Fps).n("digits",1,0,4)))+" FPS";
}
void setRenderRate(CCDirector* d,double fps){
    double before=lab.cap.target;
    const auto interval=lab.cap.select(d->getAnimationInterval(),fps);
    bool changed=lab.cap.target!=before;
    if(changed){
        framePacer={};lab.frames={};lab.nextFpsLabel=0;lab.lastClock=0;
    }
    bool reset=lab.cap.shouldRestore(d->getAnimationInterval(),d->isPaused());
    frameDevice.apply(lab.cap.target);
    if(interval>0&&!d->isPaused()&&(changed||reset||lab.nextFrameCheck==0)){
        d->setAnimationInterval(interval);
#ifdef GEODE_IS_WINDOWS
        if(auto app=CCApplication::sharedApplication())app->setAnimationInterval(interval);
#endif
    }
    lab.nextFrameCheck=nowSeconds()+.5;
}
void frameLimit(bool game){
    lab.load();auto d=CCDirector::sharedDirector();if(!d||d->isPaused())return;
    lastGameplayRate=game;
    lab.frameWarn=lab.opt(hx::FrameTime).n("threshold",25);
    setRenderRate(d,lab.cfg.enabled[hx::Fps]?lab.opt(hx::Fps).n(game?"fps":"menu",game?120:60,30,1000):0);
}
bool gameplayFrames(){
    return lab.owner&&!lab.owner->m_isPaused;
}
void paceFrame(double now){
    auto due=framePacer.deadline(now,lab.cap.target);
    if(due<=now)return;
#ifdef GEODE_IS_WINDOWS
    // Let the native QPC timer handle sub-millisecond differences on Windows.
    if(due-now<.00012)return;
#endif
    auto duration=std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(due));
    std::this_thread::sleep_until(Clock::time_point(duration));
}
