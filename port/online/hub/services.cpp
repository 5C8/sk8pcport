// port/online/hub/services.cpp - the services the game's transactions run on, and their transactor (hub.h).

#include "hub_internal.h"

#include "netcontent.h"
#include "sk8pc/log.h"

#include <string.h>

namespace Sk8Online {

void PcBlobService::AddBlob(Fesl::Transaction *, Fesl::Owner *, Fesl::BlobType type, const void *content, unsigned int size, const Fesl::BlobInfoObject *)
{
    mTransactor.Fill("AddBlob");
    PcTransactor::Request &request = mTransactor.Filled();
    // The caller frees the content once the transaction is filled (StateOnlineRecipe::AddBlob): keep a copy.
    if (type == Sk8::Net::GetBlobType(Sk8::Net::CT_Recipe) && content != NULL && size != 0)
    {
        request.recipe = true;
        request.content.assign(static_cast<const unsigned char *>(content), static_cast<const unsigned char *>(content) + size);
    }
    else if (type == Sk8::Net::GetBlobType(Sk8::Net::CT_Thumbnail))
    {
        request.thumbnail = true;
    }
}

void PcTransactor::Block(Fesl::Transaction *, Fesl::Transaction *response, unsigned long)
{
    // A blocking request is one the PC cannot answer (an XUID lookup of another user).
    if (response != NULL)
        response->SetErrorCode(Fesl::ERR_TIMEOUT);
    mFilled = Request();
}

void PcTransactor::Queue(Fesl::Transaction *request, void (*cb)(Fesl::Transaction *, void *), const Fesl::Functor2<Fesl::Transaction *, void *> *functor, void *userData)
{
    Pending pending;
    pending.id = mNextId++;
    if (mNextId <= 0)
        mNextId = 1;
    pending.request = mFilled;
    pending.cb = cb;
    pending.hasFunctor = functor != NULL;
    if (functor != NULL)
        pending.functor = *functor;
    pending.userData = userData;
    pending.waiting = false;
    pending.done = false;
    pending.error = Fesl::ERR_TIMEOUT;
    pending.blob = 0;
    mFilled = Request();

    if (request != NULL)
        request->SetId(pending.id);

    Hub *hub = TheHub();
    if (pending.request.recipe && hub != NULL && hub->Client() != NULL)
    {
        // The recipe goes to the server, which answers with its blob (RECIPE_STORED).
        hub->StoreRecipe(&pending.request.content[0], static_cast<unsigned int>(pending.request.content.size()));
        pending.waiting = true;
    }
    else if (pending.request.thumbnail)
    {
        // The server keeps no thumbnails: the upload "succeeds", as the recipe refers to one.
        pending.done = true;
        pending.error = Fesl::ERR_OK;
        pending.blob = pending.id;
    }
    else
    {
        pending.done = true;
    }
    mPending.push_back(pending);
}

void PcTransactor::Nonblock(Fesl::Transaction *request, void (*cb)(Fesl::Transaction *, void *), void *userData, unsigned long)
{
    Queue(request, cb, NULL, userData);
}

void PcTransactor::Nonblock(Fesl::Transaction *request, Fesl::Functor2<Fesl::Transaction *, void *> &functor, void *userData, unsigned long)
{
    Queue(request, NULL, &functor, userData);
}

int PcTransactor::Nonblock(Fesl::Transaction *request)
{
    Queue(request, NULL, NULL, NULL);
    return mNextId - 1;
}

void PcTransactor::Cancel(int tid)
{
    for (size_t i = 0; i < mPending.size(); ++i)
    {
        if (mPending[i].id == tid)
        {
            mPending.erase(mPending.begin() + i);
            return;
        }
    }
}

void PcTransactor::RecipeStored(unsigned __int64 blob)
{
    for (size_t i = 0; i < mPending.size(); ++i)
    {
        if (mPending[i].waiting)
        {
            mPending[i].waiting = false;
            mPending[i].done = true;
            mPending[i].error = Fesl::ERR_OK;
            mPending[i].blob = static_cast<__int64>(blob);
            sk8pc::Logf("[online] recipe stored (%u bytes)\n", static_cast<unsigned int>(mPending[i].request.content.size()));
            return;
        }
    }
}

void PcTransactor::Disconnected()
{
    // The transaction manager drops its transactions when the connection goes (TransactionManager::OnDisconnect).
    mPending.clear();
}

void PcTransactor::Idle()
{
    // The answers, in the order the requests came; a callback may start the next request of its chain.
    std::vector<Pending> due;
    for (size_t i = 0; i < mPending.size();)
    {
        if (mPending[i].done)
        {
            due.push_back(mPending[i]);
            mPending.erase(mPending.begin() + i);
        }
        else
        {
            ++i;
        }
    }
    for (size_t i = 0; i < due.size(); ++i)
    {
        Pending &pending = due[i];
        Fesl::Transaction response(4096);
        response.SetId(pending.id);
        response.SetErrorCode(pending.error);
        if (pending.error == Fesl::ERR_OK && pending.blob != 0)
            response.AddInt64("blobId", pending.blob);
        if (pending.hasFunctor)
            pending.functor(&response, pending.userData);
        else if (pending.cb != NULL)
            pending.cb(&response, pending.userData);
    }
}

} // namespace Sk8Online
