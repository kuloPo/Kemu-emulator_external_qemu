// Copyright 2016 The Android Open Source Project
//
// This software is licensed under the terms of the GNU General Public
// License version 2, as published by the Free Software Foundation, and
// may be copied, distributed, and modified under those terms.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

#include "android/emulation/AdbHostListener.h"

#include "aemu/base/async/AsyncSocketServer.h"
#include "aemu/base/async/ThreadLooper.h"
#include "aemu/base/Log.h"
#include "aemu/base/logging/Log.h"
#include "aemu/base/sockets/ScopedSocket.h"
#include "android/emulation/AdbHostServer.h"
#include "android/emulation/AdbTypes.h"
#include "android/network/LoopbackMode.h"

#include <memory>
#include <vector>

namespace android {
namespace emulation {

using android::base::AsyncSocketServer;
using android::base::ScopedSocket;

bool AdbHostListener::reset(int adbPort) {
    if (adbPort < 0) {
        mRegularAdbServer.reset();
        mJdwpServer.reset();
    } else if (!mRegularAdbServer || adbPort != mRegularAdbServer->port()) {
        CHECK(adbPort < 65536);
        const auto mode = emulatorLoopbackMode();
        mRegularAdbServer = AsyncSocketServer::createTcpLoopbackServer(
                adbPort,
                [this](int socket) {
                    return onHostServerConnection(socket, AdbPortType::RegularAdb);
                },
                mode, android::base::ThreadLooper::get());
        // Don't start listening until startListening() is called.
        if (!mRegularAdbServer) {
            // This can happen when the emulator is probing for a free port
            // at startup, so don't print a warning here.
            return false;
        }
    }
    return true;
}

int AdbHostListener::initJdwpPort() {
    if (!mJdwpServer) {
        mJdwpServer = AsyncSocketServer::createTcpLoopbackServer(
                0,
                [this](int socket) {
                    return onHostServerConnection(socket, AdbPortType::Jdwp);
                },
                emulatorLoopbackMode(), android::base::ThreadLooper::get());
        if (!mJdwpServer) {
            dwarning("Cannot allocate JDWP port for Icebox.");
            return -1;
        }
    }
    return mJdwpServer->port();
}

void AdbHostListener::startListening() {
    if (mRegularAdbServer) {
        mRegularAdbServer->startListening();
    }
    if (mJdwpServer) {
        mJdwpServer->startListening();
    }
}

void AdbHostListener::stopListening() {
    if (mRegularAdbServer) {
        mRegularAdbServer->stopListening();
    }
    if (mJdwpServer) {
        mJdwpServer->stopListening();
    }
}

void AdbHostListener::notifyServer() {
    if (mRegularAdbServer && mAdbClientPort > 0) {
        AdbHostServer::notify(mRegularAdbServer->port(), mAdbClientPort);
    }
}

bool AdbHostListener::onHostServerConnection(int socket, AdbPortType portType) {
    mGuestAgent->onHostConnection(ScopedSocket(socket), portType);
    return true;
}

}  // namespace emulation
}  // namespace android
