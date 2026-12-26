/* -*- Mode: C++; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */
/* ***** BEGIN LICENSE BLOCK *****
 * Version: NPL 1.1/GPL 2.0/LGPL 2.1
 *
 * The contents of this file are subject to the Netscape Public License
 * Version 1.1 (the "License"); you may not use this file except in
 * compliance with the License. You may obtain a copy of the License at
 * http://www.mozilla.org/NPL/
 *
 * Software distributed under the License is distributed on an "AS IS" basis,
 * WITHOUT WARRANTY OF ANY KIND, either express or implied. See the License
 * for the specific language governing rights and limitations under the
 * License.
 *
 * The Original Code is mozilla.org code.
 *
 * The Initial Developer of the Original Code is
 * Netscape Communications Corporation.
 * Portions created by the Initial Developer are Copyright (C) 1998
 * the Initial Developer. All Rights Reserved.
 *
 * Contributor(s):
 *
 * Alternatively, the contents of this file may be used under the terms of
 * either the GNU General Public License Version 2 or later (the "GPL"), or
 * the GNU Lesser General Public License Version 2.1 or later (the "LGPL"),
 * in which case the provisions of the GPL or the LGPL are applicable instead
 * of those above. If you wish to allow use of your version of this file only
 * under the terms of either the GPL or the LGPL, and not to allow others to
 * use your version of this file under the terms of the NPL, indicate your
 * decision by deleting the provisions above and replace them with the notice
 * and other provisions required by the GPL or the LGPL. If you do not delete
 * the provisions above, a recipient may use your version of this file under
 * the terms of any one of the NPL, the GPL or the LGPL.
 *
 * ***** END LICENSE BLOCK ***** */

/*
 * Low-level tests for nsXPTCStubBase::StubN dispatch.
 *
 * A synthetic nsIInterfaceInfo supplies method signatures, allowing direct
 * calls through the generated stub vtbl entries without requiring a full
 * typelib or XPConnect initialization.
 */

#include <stdio.h>
#include <string.h>

#include "xptcall.h"
#include "nsIInterfaceInfo.h"
#include "xptinfo.h"
#include "xpt_struct.h"

static int gFailures = 0;

static void
Fail(const char* what, PRUint32 methodIndex, PRUint32 paramIndex)
{
    fprintf(stderr, "FAIL: method %u param %u: %s\n",
            (unsigned)methodIndex, (unsigned)paramIndex, what);
    ++gFailures;
}

class FakeInterfaceInfo : public nsIInterfaceInfo
{
public:
    NS_DECL_ISUPPORTS
    NS_DECL_NSIINTERFACEINFO

    FakeInterfaceInfo();

private:
    static const PRUint32 kMaxParams = 20;
    static const PRUint32 kMethodCount = 12;

    struct MethodDef {
        XPTMethodDescriptor desc;
        XPTParamDescriptor params[kMaxParams];
    };

    MethodDef mMethods[kMethodCount];

    void SetupMethod(PRUint32 index, const char* name, PRUint8 nargs);
    void SetupParam(PRUint32 method, PRUint32 param,
                    PRUint8 flags, PRUint8 type);
};

NS_IMPL_ISUPPORTS1(FakeInterfaceInfo, nsIInterfaceInfo)

FakeInterfaceInfo::FakeInterfaceInfo()
{
    NS_INIT_ISUPPORTS();
    NS_ADDREF_THIS();

    memset(mMethods, 0, sizeof(mMethods));

    // Method 3: two ints and an out int.
    SetupMethod(3, "TwoInts", 3);
    SetupParam(3, 0, XPT_PD_IN, nsXPTType::T_I32);
    SetupParam(3, 1, XPT_PD_IN, nsXPTType::T_I32);
    SetupParam(3, 2, XPT_PD_OUT, nsXPTType::T_I32);

    // Method 4: two 64-bit ints and an out 64-bit int.
    SetupMethod(4, "TwoInt64s", 3);
    SetupParam(4, 0, XPT_PD_IN, nsXPTType::T_I64);
    SetupParam(4, 1, XPT_PD_IN, nsXPTType::T_I64);
    SetupParam(4, 2, XPT_PD_OUT, nsXPTType::T_I64);

    // Method 5: seven ints and an out int (exercises GPR spill).
    SetupMethod(5, "ManyInts", 8);
    for (PRUint32 i = 0; i < 7; ++i)
        SetupParam(5, i, XPT_PD_IN, nsXPTType::T_I32);
    SetupParam(5, 7, XPT_PD_OUT, nsXPTType::T_I32);

    // Method 6: two floats and an out float.
    SetupMethod(6, "TwoFloats", 3);
    SetupParam(6, 0, XPT_PD_IN, nsXPTType::T_FLOAT);
    SetupParam(6, 1, XPT_PD_IN, nsXPTType::T_FLOAT);
    SetupParam(6, 2, XPT_PD_OUT, nsXPTType::T_FLOAT);

    // Method 7: ten floats and an out float (exercises FPR spill).
    SetupMethod(7, "ManyFloats", 11);
    for (PRUint32 i = 0; i < 10; ++i)
        SetupParam(7, i, XPT_PD_IN, nsXPTType::T_FLOAT);
    SetupParam(7, 10, XPT_PD_OUT, nsXPTType::T_FLOAT);

    // Method 8: ten doubles and an out double (exercises FPR spill).
    SetupMethod(8, "ManyDoubles", 11);
    for (PRUint32 i = 0; i < 10; ++i)
        SetupParam(8, i, XPT_PD_IN, nsXPTType::T_DOUBLE);
    SetupParam(8, 10, XPT_PD_OUT, nsXPTType::T_DOUBLE);

    // Method 9: alternating ints/doubles, spilling both register classes.
    SetupMethod(9, "MixedArgs", 17);
    SetupParam(9, 0, XPT_PD_IN, nsXPTType::T_I32);
    SetupParam(9, 1, XPT_PD_IN, nsXPTType::T_DOUBLE);
    SetupParam(9, 2, XPT_PD_IN, nsXPTType::T_I32);
    SetupParam(9, 3, XPT_PD_IN, nsXPTType::T_DOUBLE);
    SetupParam(9, 4, XPT_PD_IN, nsXPTType::T_I32);
    SetupParam(9, 5, XPT_PD_IN, nsXPTType::T_DOUBLE);
    SetupParam(9, 6, XPT_PD_IN, nsXPTType::T_I32);
    SetupParam(9, 7, XPT_PD_IN, nsXPTType::T_DOUBLE);
    SetupParam(9, 8, XPT_PD_IN, nsXPTType::T_I32);
    SetupParam(9, 9, XPT_PD_IN, nsXPTType::T_DOUBLE);
    SetupParam(9, 10, XPT_PD_IN, nsXPTType::T_I32);
    SetupParam(9, 11, XPT_PD_IN, nsXPTType::T_DOUBLE);
    SetupParam(9, 12, XPT_PD_IN, nsXPTType::T_I32);
    SetupParam(9, 13, XPT_PD_IN, nsXPTType::T_DOUBLE);
    SetupParam(9, 14, XPT_PD_IN, nsXPTType::T_DOUBLE);
    SetupParam(9, 15, XPT_PD_IN, nsXPTType::T_DOUBLE);
    SetupParam(9, 16, XPT_PD_OUT, nsXPTType::T_I32);

    // Method 10: string pointers and an out string pointer.
    SetupMethod(10, "Strings", 3);
    SetupParam(10, 0, XPT_PD_IN, nsXPTType::T_CHAR_STR);
    SetupParam(10, 1, XPT_PD_IN, nsXPTType::T_CHAR_STR);
    SetupParam(10, 2, XPT_PD_OUT, nsXPTType::T_CHAR_STR);

    // Method 11: no arguments, returns an error result.
    SetupMethod(11, "NoArgs", 0);
}

void
FakeInterfaceInfo::SetupMethod(PRUint32 index, const char* name, PRUint8 nargs)
{
    memset(&mMethods[index], 0, sizeof(MethodDef));
    mMethods[index].desc.name = const_cast<char*>(name);
    mMethods[index].desc.params = mMethods[index].params;
    mMethods[index].desc.num_args = nargs;
}

void
FakeInterfaceInfo::SetupParam(PRUint32 method, PRUint32 param,
                              PRUint8 flags, PRUint8 type)
{
    XPTParamDescriptor& p = mMethods[method].params[param];
    memset(&p, 0, sizeof(p));
    p.flags = flags;
    p.type.prefix.flags = type;
}

NS_IMETHODIMP
FakeInterfaceInfo::GetMethodInfo(PRUint16 index, const nsXPTMethodInfo** info)
{
    if (index >= kMethodCount)
        return NS_ERROR_INVALID_ARG;
    *info = reinterpret_cast<const nsXPTMethodInfo*>(&mMethods[index].desc);
    return NS_OK;
}

NS_IMETHODIMP FakeInterfaceInfo::GetName(char**)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetInterfaceIID(nsIID**)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::IsScriptable(PRBool*)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetParent(nsIInterfaceInfo**)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetMethodCount(PRUint16*)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetConstantCount(PRUint16*)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetMethodInfoForName(
    const char*, PRUint16*, const nsXPTMethodInfo**)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetConstant(PRUint16, const nsXPTConstant**)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetInfoForParam(
    PRUint16, const nsXPTParamInfo*, nsIInterfaceInfo**)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetIIDForParam(
    PRUint16, const nsXPTParamInfo*, nsIID**)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetTypeForParam(
    PRUint16, const nsXPTParamInfo*, PRUint16, nsXPTType*)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetSizeIsArgNumberForParam(
    PRUint16, const nsXPTParamInfo*, PRUint16, PRUint8*)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetLengthIsArgNumberForParam(
    PRUint16, const nsXPTParamInfo*, PRUint16, PRUint8*)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetInterfaceIsArgNumberForParam(
    PRUint16, const nsXPTParamInfo*, PRUint8*)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::IsIID(const nsIID*, PRBool*)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetNameShared(const char**)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::GetIIDShared(const nsIID**)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::IsFunction(PRBool*)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP FakeInterfaceInfo::HasAncestor(const nsIID*, PRBool*)
{ return NS_ERROR_NOT_IMPLEMENTED; }
NS_IMETHODIMP_(nsresult) FakeInterfaceInfo::GetIIDForParamNoAlloc(
    PRUint16, const nsXPTParamInfo*, nsIID*)
{ return NS_ERROR_NOT_IMPLEMENTED; }

class TestStubObject : public nsXPTCStubBase
{
public:
    NS_DECL_ISUPPORTS

    TestStubObject(FakeInterfaceInfo* info);
    NS_IMETHOD GetInterfaceInfo(nsIInterfaceInfo** info);
    NS_IMETHOD CallMethod(PRUint16 methodIndex, const nsXPTMethodInfo* info,
                          nsXPTCMiniVariant* params);

    PRUint32 mCallCount;

private:
    FakeInterfaceInfo* mInfo;
};

NS_IMPL_ISUPPORTS0(TestStubObject)

TestStubObject::TestStubObject(FakeInterfaceInfo* info)
    : mCallCount(0), mInfo(info)
{
    NS_INIT_ISUPPORTS();
    NS_ADDREF_THIS();
    NS_ADDREF(mInfo);
}

NS_IMETHODIMP
TestStubObject::GetInterfaceInfo(nsIInterfaceInfo** info)
{
    *info = mInfo;
    NS_ADDREF(*info);
    return NS_OK;
}

NS_IMETHODIMP
TestStubObject::CallMethod(PRUint16 methodIndex, const nsXPTMethodInfo* info,
                           nsXPTCMiniVariant* params)
{
    (void) info;
    ++mCallCount;

    switch (methodIndex) {
    case 3:
        if (params[0].val.i32 != 11 || params[1].val.i32 != 31)
            Fail("bad int arguments", methodIndex, 0);
        *static_cast<PRInt32*>(params[2].val.p) = 42;
        return NS_OK;

    case 4:
        if (params[0].val.i64 != PRInt64(0x1111111111111111LL) ||
            params[1].val.i64 != PRInt64(0x2222222222222222LL))
            Fail("bad int64 arguments", methodIndex, 0);
        *static_cast<PRInt64*>(params[2].val.p) =
            PRInt64(0x3333333333333333LL);
        return NS_OK;

    case 5:
        for (PRUint32 i = 0; i < 7; ++i) {
            if (params[i].val.i32 != PRInt32((i + 1) * 10))
                Fail("bad spilled int argument", methodIndex, i);
        }
        *static_cast<PRInt32*>(params[7].val.p) = 28;
        return NS_OK;

    case 6:
        if (params[0].val.f != 1.5f || params[1].val.f != 2.25f)
            Fail("bad float arguments", methodIndex, 0);
        *static_cast<float*>(params[2].val.p) = 3.75f;
        return NS_OK;

    case 7:
        for (PRUint32 i = 0; i < 10; ++i) {
            if (params[i].val.f != float(i + 1))
                Fail("bad float argument", methodIndex, i);
        }
        *static_cast<float*>(params[10].val.p) = 55.0f;
        return NS_OK;

    case 8:
        for (PRUint32 i = 0; i < 10; ++i) {
            if (params[i].val.d != double(i + 1))
                Fail("bad double argument", methodIndex, i);
        }
        *static_cast<double*>(params[10].val.p) = 55.0;
        return NS_OK;

    case 9: {
        static const PRUint32 doubleParams[] = {
            1, 3, 5, 7, 9, 11, 13, 14, 15
        };
        for (PRUint32 i = 0; i < 7; ++i) {
            if (params[i * 2].val.i32 != PRInt32(i + 1))
                Fail("bad mixed int argument", methodIndex, i * 2);
        }
        for (PRUint32 i = 0; i < 9; ++i) {
            PRUint32 p = doubleParams[i];
            if (params[p].val.d != double(i + 1))
                Fail("bad mixed double argument", methodIndex, p);
        }
        *static_cast<PRInt32*>(params[16].val.p) = 28;
        return NS_OK;
    }

    case 10:
        if (strcmp(static_cast<const char*>(params[0].val.p), "moo") != 0 ||
            strcmp(static_cast<const char*>(params[1].val.p), "cow") != 0)
            Fail("bad string arguments", methodIndex, 0);
        *static_cast<char**>(params[2].val.p) = const_cast<char*>("milk");
        return NS_OK;

    case 11:
        return NS_ERROR_FAILURE;

    default:
        Fail("unexpected method index", methodIndex, 0);
        return NS_ERROR_UNEXPECTED;
    }
}

static void*
GetVtableEntry(TestStubObject* obj, PRUint32 index)
{
    void** vtable = *reinterpret_cast<void***>(obj);
    return vtable[index];
}

int
main()
{
    FakeInterfaceInfo* info = new FakeInterfaceInfo();
    TestStubObject* obj = new TestStubObject(info);

    // Method 3: (int, int, out int)
    {
        typedef PRUint32 (*Fn)(TestStubObject*, PRInt32, PRInt32, PRInt32*);
        PRInt32 out = 0;
        Fn fn = reinterpret_cast<Fn>(GetVtableEntry(obj, 3));
        PRUint32 rv = fn(obj, 11, 31, &out);
        if (rv != NS_OK || out != 42)
            Fail("method 3 result mismatch", 3, 2);
    }

    // Method 4: (int64, int64, out int64)
    {
        typedef PRUint32 (*Fn)(TestStubObject*, PRInt64, PRInt64, PRInt64*);
        PRInt64 out = 0;
        Fn fn = reinterpret_cast<Fn>(GetVtableEntry(obj, 4));
        PRUint32 rv = fn(obj,
                         PRInt64(0x1111111111111111LL),
                         PRInt64(0x2222222222222222LL),
                         &out);
        if (rv != NS_OK || out != PRInt64(0x3333333333333333LL))
            Fail("method 4 result mismatch", 4, 2);
    }

    // Method 5: (7 ints, out int)
    {
        typedef PRUint32 (*Fn)(TestStubObject*,
                               PRInt32, PRInt32, PRInt32, PRInt32,
                               PRInt32, PRInt32, PRInt32, PRInt32*);
        PRInt32 out = 0;
        Fn fn = reinterpret_cast<Fn>(GetVtableEntry(obj, 5));
        PRUint32 rv = fn(obj, 10, 20, 30, 40, 50, 60, 70, &out);
        if (rv != NS_OK || out != 28)
            Fail("method 5 result mismatch", 5, 7);
    }

    // Method 6: (float, float, out float)
    {
        typedef PRUint32 (*Fn)(TestStubObject*, float, float, float*);
        float out = 0.0f;
        Fn fn = reinterpret_cast<Fn>(GetVtableEntry(obj, 6));
        PRUint32 rv = fn(obj, 1.5f, 2.25f, &out);
        if (rv != NS_OK || out != 3.75f)
            Fail("method 6 result mismatch", 6, 2);
    }

    // Method 7: (10 floats, out float)
    {
        typedef PRUint32 (*Fn)(TestStubObject*,
                               float, float, float, float, float,
                               float, float, float, float, float, float*);
        float out = 0.0f;
        Fn fn = reinterpret_cast<Fn>(GetVtableEntry(obj, 7));
        PRUint32 rv = fn(obj, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f,
                         6.0f, 7.0f, 8.0f, 9.0f, 10.0f, &out);
        if (rv != NS_OK || out != 55.0f)
            Fail("method 7 result mismatch", 7, 10);
    }

    // Method 8: (10 doubles, out double)
    {
        typedef PRUint32 (*Fn)(TestStubObject*,
                               double, double, double, double, double,
                               double, double, double, double, double, double*);
        double out = 0.0;
        Fn fn = reinterpret_cast<Fn>(GetVtableEntry(obj, 8));
        PRUint32 rv = fn(obj, 1.0, 2.0, 3.0, 4.0, 5.0,
                         6.0, 7.0, 8.0, 9.0, 10.0, &out);
        if (rv != NS_OK || out != 55.0)
            Fail("method 8 result mismatch", 8, 10);
    }

    // Method 9: (7 ints, 9 doubles, out int), both classes spilling.
    {
        typedef PRUint32 (*Fn)(TestStubObject*,
                               PRInt32, double, PRInt32, double,
                               PRInt32, double, PRInt32, double,
                               PRInt32, double, PRInt32, double,
                               PRInt32, double, double, double, PRInt32*);
        PRInt32 out = 0;
        Fn fn = reinterpret_cast<Fn>(GetVtableEntry(obj, 9));
        PRUint32 rv = fn(obj,
                         1, 1.0, 2, 2.0, 3, 3.0, 4, 4.0, 5, 5.0,
                         6, 6.0, 7, 7.0, 8.0, 9.0, &out);
        if (rv != NS_OK || out != 28)
            Fail("method 9 result mismatch", 9, 16);
    }

    // Method 10: (string, string, out string)
    {
        typedef PRUint32 (*Fn)(TestStubObject*,
                               const char*, const char*, char**);
        char* out = 0;
        Fn fn = reinterpret_cast<Fn>(GetVtableEntry(obj, 10));
        PRUint32 rv = fn(obj, "moo", "cow", &out);
        if (rv != NS_OK || out == 0 || strcmp(out, "milk") != 0)
            Fail("method 10 result mismatch", 10, 2);
    }

    // Method 11: (no args), verify error result propagation.
    {
        typedef PRUint32 (*Fn)(TestStubObject*);
        Fn fn = reinterpret_cast<Fn>(GetVtableEntry(obj, 11));
        PRUint32 rv = fn(obj);
        if (rv != NS_ERROR_FAILURE)
            Fail("method 11 result mismatch", 11, 0);
    }

    if (obj->mCallCount != 9)
        Fail("unexpected CallMethod count", 0, 0);

    if (gFailures == 0) {
        printf("PASS\n");
        return 0;
    }

    printf("FAIL (%d failures)\n", gFailures);
    return 1;
}
