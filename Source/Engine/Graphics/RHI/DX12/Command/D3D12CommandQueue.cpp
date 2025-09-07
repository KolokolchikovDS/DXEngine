#include "D3D12CommandQueue.ixx"
#include <MathHelper.h>
#include "D3D12CommandList.ixx"
#include "D3D12CommandManager.ixx"

CommandQueue::CommandQueue(D3D12_COMMAND_LIST_TYPE type, ID3D12Device* device) : mType(type)
{
    assert(device);
    Initialize(device);
}

CommandQueue::~CommandQueue()
{
    if (mEventHandle)
    {
        if (!CloseHandle(mEventHandle))
        {
            LOG_ERROR("Failed to close event handle.");
        }
        mEventHandle = nullptr;
    }
}

CommandQueue::CommandQueue(CommandQueue&& other) noexcept
    : mCurrentFenceValue(other.mCurrentFenceValue), mLastCompletedFenceValue(other.mLastCompletedFenceValue), mFence(std::move(other.mFence)),
      mCommandQueue(std::move(other.mCommandQueue)), mEventHandle(other.mEventHandle), mType(other.mType)
{
}

CommandQueue& CommandQueue::operator=(CommandQueue&& other) noexcept
{
    if (this != &other)
    {
        if (mEventHandle)
        {
            CloseHandle(mEventHandle);
            mEventHandle = nullptr;
        }
        mCurrentFenceValue = other.mCurrentFenceValue;
        mLastCompletedFenceValue = other.mLastCompletedFenceValue;
        mFence = std::move(other.mFence);
        mCommandQueue = std::move(other.mCommandQueue);
        mEventHandle = other.mEventHandle;
        mType = other.mType;
    }
    return *this;
}

UINT64 CommandQueue::ExecuteCommandList(CD3D12CommandList* list)
{
    if (!IsValidState()) return 0;

    assert(list);
    if (!list)
    {
        LOG_ERROR("CommandQueue::ExecuteCommandList: list pointer is nullptr");
        return 0;
    }

    if (!list->Close())
    {
        LOG_MESSAGE("Command list allready is closed");
    }

    std::lock_guard<std::mutex> LockGuard(mFenceMutex);

    ID3D12CommandList* cmdsLists[] = {list->GetCommandList()};
    mCommandQueue->ExecuteCommandLists(_countof(cmdsLists), cmdsLists);

    mCommandQueue->Signal(mFence.Get(), ++mCurrentFenceValue);

    list->SetFenceValue(mCurrentFenceValue);

    return mCurrentFenceValue;
}

bool CommandQueue::WaitForFence(UINT64 fenceValue)
{
    if (!IsValidState()) return false;

    if (IsFenceComplete(fenceValue))
    {
        return true;
    }
    else
    {
        std::lock_guard<std::mutex> LockGuard(mEventMutex);
        mFence->SetEventOnCompletion(fenceValue, mEventHandle);
        WaitForSingleObject(mEventHandle, INFINITE);
        mLastCompletedFenceValue = fenceValue;
        return true;
    }
}

bool CommandQueue::FlushCommandQueue()
{
    if (!IsValidState()) return false;

    std::lock_guard<std::mutex> LockGuard(mEventMutex);
    mCommandQueue->Signal(mFence.Get(), ++mCurrentFenceValue) >> Kds::App::Check;
    if (mFence->GetCompletedValue() < mCurrentFenceValue)
    {
        mFence->SetEventOnCompletion(mCurrentFenceValue, mEventHandle);
        WaitForSingleObject(mEventHandle, INFINITE);
    }
    LOG_MESSAGE("Command queue has been flushed.");
    mLastCompletedFenceValue = mCurrentFenceValue;
    return true;
}

bool CommandQueue::IsFenceComplete(UINT64 FenceValue)
{
    if (FenceValue > mLastCompletedFenceValue)
    {
        mLastCompletedFenceValue = MathHelper::Max(mLastCompletedFenceValue, mFence->GetCompletedValue());
    }
    return FenceValue <= mLastCompletedFenceValue;
}

void CommandQueue::Initialize(ID3D12Device* device)
{
    if (mFence && mCommandQueue)
    {
        LOG_WARNING("CommandQueue is already initialized.");
        return;
    }

    // Create Event
    mEventHandle = CreateEventEx(nullptr, nullptr, false, EVENT_ALL_ACCESS);
    if (!mEventHandle)
    {
        LOG_ERROR("Failed to create event handle.");
        assert(false);
        return;
    }

    // Create Command Objects
    device->CreateFence(mCurrentFenceValue, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&mFence)) >> Kds::App::Check;

    D3D12_COMMAND_QUEUE_DESC queueDesc = {};
    queueDesc.Type = mType;
    queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    queueDesc.NodeMask = 0;

    device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&mCommandQueue)) >> Kds::App::Check;
    mCommandQueue->SetName(L"Command Queue");
}

bool CommandQueue::isValidState()
{
    assert(mFence && mCommandQueue && mEventHandle);

    if (!mFence)
    {
        LOG_ERROR("CommandQueue: Attempt to access a nullptr mFence");
        return false;
    }

    if (!mCommandQueue)
    {
        LOG_ERROR("CommandQueue: Attempt to access a nullptr mCommandQueue");
        return false;
    }

    if (!mEventHandle)
    {
        LOG_ERROR("CommandQueue: Attempt to access a nullptr mEventHandle");
        return false;
    }

    return true;
}
