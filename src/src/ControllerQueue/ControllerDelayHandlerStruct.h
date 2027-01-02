#ifndef CONTROLLERQUEUE_CONTROLLER_DELAY_HANDLER_STRUCT_H
#define CONTROLLERQUEUE_CONTROLLER_DELAY_HANDLER_STRUCT_H

#include "../../ESPEasy_common.h"

#include "../ControllerQueue/Queue_element_base.h"

#include "../DataStructs/ControllerSettingsStruct.h"
#include "../DataStructs/TimingStats.h"
#include "../DataStructs/UnitMessageCount.h"
#include "../ESPEasyCore/ESPEasy_Log.h"
#include "../Globals/CPlugins.h"
#include "../Globals/ESPEasy_Scheduler.h"
#include "../Helpers/_CPlugin_Helper.h"
#include "../Helpers/ESPEasy_Storage.h"
#include "../Helpers/ESPEasy_time_calc.h"
#include "../Helpers/Memory.h"
#include "../Helpers/Networking.h"
#include "../Helpers/Scheduler.h"
#include "../Helpers/StringConverter.h"


#include <deque>
#include <memory> // For std::unique_ptr
#include <new>    // std::nothrow

#ifndef CONTROLLER_QUEUE_MINIMAL_EXPIRE_TIME
  # define CONTROLLER_QUEUE_MINIMAL_EXPIRE_TIME 10000
#endif // ifndef CONTROLLER_QUEUE_MINIMAL_EXPIRE_TIME

typedef bool (*do_process_function)(cpluginID_t,
                                    const Queue_element_base&,
                                    ControllerSettingsStruct&);

/*********************************************************************************************\
* ControllerDelayHandlerStruct
\*********************************************************************************************/
struct ControllerDelayHandlerStruct {
  ControllerDelayHandlerStruct();

  bool cacheControllerSettings(controllerIndex_t ControllerIndex);
  void cacheControllerSettings(const ControllerSettingsStruct& settings);

  bool readyToProcess(const Queue_element_base& element) const;

  // Return true when no new element can be added.
  // When "delete_oldest" is set, only low memory is checked, as addToQueue() will make room for the new element.
  bool queueFull(controllerIndex_t controller_idx) const;

  // Return true if message is already present in the queue
  bool isDuplicate(const Queue_element_base& element) const;

  // Try to add to the queue, if permitted by "delete_oldest"
  // Return true when item was added, or skipped as it was considered a duplicate
  bool addToQueue(UP_Queue_element_base element);

  // Get the next element.
  // Remove front element when max_retries is reached.
  Queue_element_base* getNext();

  // Mark as processed and return time to schedule for next process.
  // Return 0 when nothing to process.
  // @param remove_from_queue indicates whether the elements should be removed from the queue.
  uint32_t markProcessed(bool remove_from_queue);

  uint32_t getNextScheduleTime() const;

  // Set the "lastSend" to "now" + some additional delay.
  // This will cause the next schedule time to be delayed to
  // msecFromNow + minTimeBetweenMessages
  void   setAdditionalDelay(uint32_t msecFromNow);

  size_t getQueueMemorySize() const;

  // Remove all queued elements of this controller, to be called when the controller is exiting.
  // Return true when the queue isn't used by any other enabled controller of the same type, so it can be deleted.
  bool   removeController(cpluginID_t       cpluginID,
                          controllerIndex_t controller_idx);

  void   process(
    cpluginID_t              cpluginID,
    do_process_function      func,
    TimingStatsElements      timerstats_id,
    SchedulerIntervalTimer_e timerID);

  // Check only the number of elements, regardless of "delete_oldest"
  bool maxQueueDepthReached() const { return sendQueue.size() >= max_queue_depth; }

private:

  bool lowMemory(controllerIndex_t controller_idx) const;

  // The first element is being processed, between getNext() and markProcessed(), so it can't be deleted.
  bool frontInProcess = false;

public:

  std::deque<UP_Queue_element_base>sendQueue;
  mutable UnitLastMessageCount_map unitLastMessageCount;
  uint32_t                         lastSend               = 0;
  uint32_t                         minTimeBetweenMessages = CONTROLLER_DELAY_QUEUE_DELAY_DFLT;
  uint32_t                         expire_timeout         = 0;
  uint8_t                          max_queue_depth        = CONTROLLER_DELAY_QUEUE_DEPTH_DFLT;
  uint8_t                          attempt                = 0;
  uint8_t                          max_retries            = CONTROLLER_DELAY_QUEUE_RETRY_DFLT;
  bool                             delete_oldest          = false;
  bool                             must_check_reply       = false;
  bool                             deduplicate            = false;
  bool                             useLocalSystemTime     = false;

};


#endif // CONTROLLERQUEUE_CONTROLLER_DELAY_HANDLER_STRUCT_H
