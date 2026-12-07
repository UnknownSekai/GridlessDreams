#pragma once
#include <stdint.h>

#ifdef __ANDROID__
#define IL2CPP_OFFSETS(X) \
    X("mscorlib.dll", "System", "Type", "GetType", 1, 0xa23a9d0) \
    X("UnityEngine.CoreModule.dll", "UnityEngine", "Application", "get_persistentDataPath", 0, 0xc379424) \
    X("UnityEngine.CoreModule.dll", "UnityEngine", "Application", "SetLogCallbackDefined", 1, 0xc3795dc)
#define IL2CPP_FIELDS(X) \
    X("mscorlib.dll", "System", "Exception", "_message", 24) \
    X("mscorlib.dll", "System", "Exception", "_stackTrace", 56) \
    X("mscorlib.dll", "System", "Exception", "native_trace_ips", 128)
#define RVA_IL2CPP_STRING_NEW 0x52a0d60
#define RVA_IL2CPP_ARRAY_NEW 0x52a03d8
#define RVA_IL2CPP_OBJECT_NEW 0x52a0cfc
#define RVA_IL2CPP_DOMAIN_GET 0x52a0920
#define RVA_IL2CPP_DOMAIN_ASSEMBLY_OPEN 0x52a0924
#define RVA_IL2CPP_ASSEMBLY_GET_IMAGE 0x52a03f0
#define RVA_IL2CPP_CLASS_FROM_NAME 0x52a0428
#define RVA_IL2CPP_CLASS_GET_TYPE 0x52a04d4
#define RVA_IL2CPP_TYPE_GET_OBJECT 0x52a0dd4
#define RVA_IL2CPP_CLASS_GET_METHOD_FROM_NAME 0x52a0450
#define RVA_IL2CPP_RUNTIME_INVOKE 0x52a0d44
#define RVA_IL2CPP_OBJECT_UNBOX 0x52a0d1c
#define RVA_IL2CPP_GET_CORLIB 0x52a03b8
#define RVA_IL2CPP_GCHANDLE_NEW 0x52a0b90
#define RVA_IL2CPP_GCHANDLE_GET_TARGET 0x52a0bd0
#define RVA_IL2CPP_GCHANDLE_FREE 0x52a0c18
#define RVA_IL2CPP_GC_WBARRIER_SET_FIELD 0x52a0bfc
#define RVA_IL2CPP_THREAD_ATTACH 0x52a0d7c
#define RVA_IL2CPP_THREAD_DETACH 0x52a0d80
#define RVA_IL2CPP_CLASS_GET_NAME 0x52a0454
#define RVA_IL2CPP_CLASS_GET_NAMESPACE 0x52a0458
#define RVA_IL2CPP_CLASS_GET_ELEMENT_CLASS 0x52a042c
#define RVA_IL2CPP_CLASS_GET_PARENT 0x52a045c
#define RVA_IL2CPP_METHOD_GET_NAME 0x52a0c64
#define RVA_IL2CPP_METHOD_GET_CLASS 0x52a0c7c
#define RVA_IL2CPP_CLASS_GET_FIELD_FROM_NAME 0x52a0448
#define RVA_IL2CPP_FIELD_STATIC_GET_VALUE 0x52a0b0c
#define RVA_IL2CPP_FIELD_STATIC_SET_VALUE 0x52a0b10
#define BAKED_TEXT_VADDR 0x4c2ec44
#else
#define IL2CPP_OFFSETS(X) \
    X("mscorlib.dll", "System", "Type", "GetType", 1, 0x7b11b24) \
    X("UnityEngine.CoreModule.dll", "UnityEngine", "Application", "get_persistentDataPath", 0, 0x9eb7e5c) \
    X("UnityEngine.CoreModule.dll", "UnityEngine", "Application", "SetLogCallbackDefined", 1, 0x9eb80bc)
#define IL2CPP_FIELDS(X) \
    X("mscorlib.dll", "System", "Exception", "_message", 24) \
    X("mscorlib.dll", "System", "Exception", "_stackTrace", 56) \
    X("mscorlib.dll", "System", "Exception", "native_trace_ips", 128)
#define RVA_IL2CPP_STRING_NEW 0xf85474
#define RVA_IL2CPP_ARRAY_NEW 0xf87360
#define RVA_IL2CPP_OBJECT_NEW 0xf525e8
#define RVA_IL2CPP_DOMAIN_GET 0xf9c168
#define RVA_IL2CPP_DOMAIN_ASSEMBLY_OPEN 0xf52404
#define RVA_IL2CPP_ASSEMBLY_GET_IMAGE 0x117c30
#define RVA_IL2CPP_CLASS_FROM_NAME 0xfa66a4
#define RVA_IL2CPP_CLASS_GET_TYPE 0xb3cab0
#define RVA_IL2CPP_TYPE_GET_OBJECT 0xf89708
#define RVA_IL2CPP_CLASS_GET_METHOD_FROM_NAME 0xfb0370
#define RVA_IL2CPP_RUNTIME_INVOKE 0xfae2c4
#define RVA_IL2CPP_OBJECT_UNBOX 0x7f63c
#define RVA_IL2CPP_GET_CORLIB 0xfa64c4
#define RVA_IL2CPP_GCHANDLE_NEW 0xf540ec
#define RVA_IL2CPP_GCHANDLE_GET_TARGET 0xf54650
#define RVA_IL2CPP_GCHANDLE_FREE 0xf54824
#define RVA_IL2CPP_GC_WBARRIER_SET_FIELD 0xf5259c
#define RVA_IL2CPP_THREAD_ATTACH 0xf9f64c
#define RVA_IL2CPP_THREAD_DETACH 0xf9f708
#define RVA_IL2CPP_CLASS_GET_NAME 0xc1824c
#define RVA_IL2CPP_CLASS_GET_NAMESPACE 0xc0cb2c
#define RVA_IL2CPP_CLASS_GET_ELEMENT_CLASS 0xc9ff44
#define RVA_IL2CPP_CLASS_GET_PARENT 0xfb0594
#define RVA_IL2CPP_METHOD_GET_NAME 0xc0cb2c
#define RVA_IL2CPP_METHOD_GET_CLASS 0xcc31b8
#define RVA_IL2CPP_CLASS_GET_FIELD_FROM_NAME 0xfb00ec
#define RVA_IL2CPP_FIELD_STATIC_GET_VALUE 0xfacb34
#define RVA_IL2CPP_FIELD_STATIC_SET_VALUE 0xfacbe4
#define BAKED_TEXT_VADDR 0x0
#endif
