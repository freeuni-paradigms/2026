# Graph of life - ნაკადები (50 ქულა)
თქვენი ამოცანაა სიმულაცია გაუკეთოთ `Game of life` თამაშის ვარიაციას. თამაში მდგომარეობს შემდეგში:

* მოცემული გაქვთ `num_nodes` რაოდენობის მქონე წვეროებისგან შემდგარი გრაფი, სადაც წვეროები გადანომრილია `0`-იდან `num_nodes - 1`-ის ჩათვლით.
* თითოეული წვერო შეიძლება იყოს ცოცხალი ან მკვდარი.
* თამაში მიმდინარეობს `num_iterations` რაოდენობის იტერაციად.
* ყოველი იტერაციის ბოლოს მხოლოდ ის წვეროები არიან ცოცხლები რომლებსაც იტერაციის დასაწყისში ზუსტად 2 ან 3 ცოცხალი მეზობელი წვერო ჰყავდა.

მაგალითად თუ იტერაციის დასაწყისში გრაფში გვაქვს ქვემოთ მარცხენა სურათში ნაჩვენები სიტუაცია (მწვანე აღნიშნავს ცოცხახლს, ხოლო შავი მკვდარს), მაშინ იტერაციის ბოლოს მხოლოდ `1` და `2` ნომრის წვეროები იქნებიან ცოცხლები.

```mermaid
flowchart LR
  subgraph before ["იტერაციის დასაწყისი"]
    a0((0)) --- a1((1))
    a0 --- a2((2))
    a1 --- a3((3))
    a2 --- a3
  end
  subgraph after ["იტერაციის ბოლო"]
    b0((0)) --- b1((1))
    b0 --- b2((2))
    b1 --- b3((3))
    b2 --- b3
  end
  classDef alive fill:#2e7d32,stroke:#1b5e20,color:#fff
  class a0,a3,b1,b2 alive
```

თამაშის სიმულაცია უნდა მოახდინოთ შემდეგი უკვე იმპლემენტირებული ფუნქციების გამოყენებით:

* bool IsAlive(int id) - აბრუნებს მოცემული ნომრის წვერო არის თუ არა ცოცხალი: `true` ცოცხალი, ხოლო `false` მკვდარი.
* void SetIsAlive(int id, bool alive) - მონიშნავს მითითებულ წვეროს ცოცხლად ან მკვდარად.
* int GetNumNeighbors(int id) - აბრუნებს მითითებული წვეროს მეზობელი წვეროების რაოდენობას.
* int\* GetNeighbors(int id) - აბრუნებს მითითებული წვეროს მოზობელი წვეროების მასივზე მიმთითებელს.
* void PrintAll() - ეკრანზე დაბეჭდავს გრაფის მიმდინარე მდგომარეობას.

იმპლემენტაცია უნდა გაუკეთოთ `void SimulateGraphOfLife(int num_nodes, int num_iterations)` ფუნქციას, რომელმაც:

* თითოეული წვეროს დამუშავება უნდა გაუშვას დამოუკიდებელ ნაკადში, ანუ ჯამში ზუსტად `num_nodes` რაოდენობის ნაკადი უნდა გამოიყენოთ.
* წვეროების ნაკადებმა ყოველი იტერაციის დასაწყისში უნდა დაითვალონ რამდენი ცოცხალი მეზობელი წვერო ყავთ, ხოლო შემდეგ უნდა გამოიძახონ `SetIsAlive` (მიმდინარე წვეროზე) იმის მიხედვით იტერაციის ბოლოს წვერო ცოცხალი რჩება/ხდება თუ არა.
* ყოველი იტერაციის ბოლოს, შემდეგი იტერაციის დაწყებამდე, `PrintAll` ფუნქცია უნდა იქნას გამოძახებული ზუსტად ერთხელ. ანუ ჯამში `PrintAll` უნდა გამოიძახოთ `num_iterations`-ჯერ. არ აქვს მნიშვნელობა რომელი ნაკადი გამოიძახებს `PrintAll` ფუნქციას.
* `SimulateGraphOfLife` ფუნქცია მუშაობის დასრულებამდე უნდა დაელოდოს ყველა წვეროს ნაკადის დასრულებას.

**ნაშრომი ხელით შემოწმდება. ყურადღება მიექცევა ლოგიკის სისწორეს და კონკურენტული ბიბლიოთეკების ლოგიკურად სწორად გამოყენებას.**

---

## <semaphore.h>

* sem_t: სემაფორის ტიპის სტრუქტურა
* int sem_init(sem_t \*sem, int pshared, unsigned int value); -- initializes the unnamed semaphore at the address pointed to by sem. The value argument specifies the initial value for the semaphore.
* int sem_destroy(sem_t \*sem); -- destroys the unnamed semaphore at the address pointed to by sem.
* int sem_post(sem_t \*sem); -- increments (unlocks) the semaphore pointed to by sem.  If the semaphore's value consequently becomes greater than zero, then another process or thread blocked in a sem_wait(3) call will be woken up and proceed to lock the semaphore.
* int sem_wait(sem_t \*sem); -- decrements (locks) the semaphore pointed to by sem.  If the semaphore's value is greater than zero, then the decrement proceeds, and the function returns, immediately.  If the semaphore currently has the value zero, then the call blocks until either it becomes possible to perform the decrement (i.e., the semaphore value rises above zero), or a signal handler interrupts the call.
* int sem_getvalue(sem_t \*restrict sem, int \*restrict sval); -- places the current value of the semaphore pointed to sem into the integer pointed to by sval.

## <pthread.h>
* pthread_t: ნაკატის ტიპის სტრუქტურა
* int pthread_create(pthread_t \*thread, const pthread_attr_t \*attr, void \*(\*start_routine) (void \*), void \*arg); -- The pthread_create() function starts a new thread in the calling process.  The new thread starts execution by invoking start_routine(); arg is passed as the sole argument of start_routine().
* int pthread_join(pthread_t thread, void \*\*retval); -- The pthread_join() function waits for the thread specified by thread to terminate.  If that thread has already terminated, then pthread_join() returns immediately.  The thread specified by thread must be joinable.
* void pthread_exit(void \*retval); -- The pthread_exit() function terminates the calling thread and returns a value via retval that (if the thread is joinable) is available to another thread in the same process that calls pthread_join(3).
* pthread_mutex_t: მუტექსის ტიპის სტრუქტურა
* int pthread_mutex_init(pthread_mutex_t \*mutex, const pthread_mutexattr_t \*attr); -- The pthread_mutex_init() function initialises the mutex referenced by mutex with attributes specified by attr. If attr is NULL, the default mutex attributes are used; the effect is the same as passing the address of a default mutex attributes object. Upon successful initialisation, the state of the mutex becomes initialised and unlocked.
* int pthread_mutex_destroy(pthread_mutex_t \*mutex); -- The pthread_mutex_destroy() function destroys the mutex object referenced by mutex; the mutex object becomes, in effect, uninitialised. An implementation may cause pthread_mutex_destroy() to set the object referenced by mutex to an invalid value. A destroyed mutex object can be re-initialised using pthread_mutex_init(); the results of otherwise referencing the object after it has been destroyed are undefined.
* int pthread_mutex_lock(pthread_mutex_t \*mutex); -- The mutex object referenced by mutex shall be locked by calling pthread_mutex_lock(). If the mutex is already locked, the calling thread shall block until the mutex becomes available. This operation shall return with the mutex object referenced by mutex in the locked state with the calling thread as its owner.
* int pthread_mutex_unlock(pthread_mutex_t \*mutex); -- he pthread_mutex_unlock() function shall release the mutex object referenced by mutex. The manner in which a mutex is released is dependent upon the mutex's type attribute. If there are threads blocked on the mutex object referenced by mutex when pthread_mutex_unlock() is called, resulting in the mutex becoming available, the scheduling policy shall determine which thread shall acquire the mutex.
* int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex); -- The pthread_cond_wait() and pthread_cond_timedwait() functions are used to block on a condition variable. They are called with mutex locked by the calling thread or undefined behaviour will result. These functions atomically release mutex and cause the calling thread to block on the condition variable cond; atomically here means "atomically with respect to access by another thread to the mutex and then the condition variable". That is, if another thread is able to acquire the mutex after the about-to-block thread has released it, then a subsequent call to pthread_cond_signal() or pthread_cond_broadcast() in that thread behaves as if it were issued after the about-to-block thread has blocked. Upon successful return, the mutex has been locked and is owned by the calling thread.
