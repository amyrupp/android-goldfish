/*
 * Copyright (C) 2008 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

package com.android.sdksetup;

import android.os.SystemProperties;
import android.util.Log;

/**
 * Entry point for SDK SetupWizard.
 *
 */
public class DefaultActivity extends com.android.emulatorprovisionlib.ProvisionActivity {
    @Override
    protected String TAG() { return "SdkSetup"; }

    @Override
    protected boolean provisionRequired() {
        String autoEmulProvision = SystemProperties.get("ro.automotive_emulator.provisioning", "");
        Log.i(TAG(), "ro.automotive_emulator.provisioning: " + autoEmulProvision);
        return (super.provisionRequired() || autoEmulProvision.equals("SdkSetup"));
    }
}
