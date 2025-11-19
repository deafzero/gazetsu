#include <jni.h>
#include <string>
#include <android/log.h>
#include "Feora.h"
#include <thread>
#include <unistd.h>


feora::Feora infinityAll;

int infinityAll_func(void *instance, int tipe)
{
    if (instance == nullptr || !infinityAll.enabled){

        // 1. int = return
        // 2. void * = type of instance
        // 3. int = for parameter
        // jika ada lebih dari 1 parameter bisa diterukan <int, int, int > and more

        return infinityAll.callOriginal<int, void *, int>(instance, 2);
    }
    return 999999;

}


extern "C" {
    JNIEXPORT jstring JNICALL
    Java_com_android_gazetsuv2_GazetsuCpp_SayHello(JNIEnv *env, jclass clazz) {
        return env->NewStringUTF("hello");
    }
    JNIEXPORT void JNICALL
    Java_com_android_gazetsuv2_GazetsuCpp_onUnlimited(JNIEnv *env, jclass clazz, jboolean isActive) {

        // default is false
        infinityAll.setEnabled(isActive);
    }


}


// libname
#define LIBNAME "libil2cpp.so"

__attribute__((constructor))
void gazetsu_start() {


    std::thread([](){
        {   // for make better in memory
            feora::Feora gazetsu;
            while (!gazetsu.isLibraryLoaded(LIBNAME)) {
                sleep(1);
            }
        }

        // in below u can install the hook

        //  use rva offset
        infinityAll.hookAddress((void *)(infinityAll.getLibraryBase(LIBNAME) + 0x397709C), (void *) infinityAll_func);
//        feora::HookStatus isSucces  = infinityAll.hookAddress((void *)(infinityAll.getLibraryBase(LIBNAME) + 0x397709C), (void *) infinityAll_func);
//
//     u can status hook
//        switch(isSucces) {
//            case feora::HookStatus::SUCCESS:
//                printf("Hook is success!");
//                break;
//            default:
//                printf("Hook is failed!");
//                break
//        }

    }).detach();

    return;
}
