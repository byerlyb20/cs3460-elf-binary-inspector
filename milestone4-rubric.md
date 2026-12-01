**Implementation and Evaluation**
=================================

The goal of this milestone is to **implement the system design proposed in the previous milestone, refactor your existing code, and verify the final implementation through testing**. You may adjust your design during implementation. However, **if your design changes, you must update your design document accordingly**.

**Requirements**
----------------

### 1\. System Implementation

*   Implement the major classes, interfaces, and interactions proposed in your design document.
    
*   Refactor your existing code according to the proposed design.
    
*   Ensure that the project retains its required functionality.
    

Your final implementation should be consistent with your updated design document.

### **2\. C++ Language Features**

Your implementation should demonstrate appropriate use of C++ features introduced in this course.

**Required:**

*   Classes and encapsulation (`public`, `private`, etc.).
    
*   Constructors and destructors.
    
*   Class relationships (composition or inheritance).
    

**Additionally, apply at least two of the following:**

*   Inheritance and runtime polymorphism (`virtual`, `override`).
    
*   Operator overloading.
    
*   Smart pointers (`std::unique_ptr`, `std::shared_ptr`).
    
*   Exception handling (`try`, `catch`, `throw`).
    
*   STL containers and algorithms.
    

Use these features where they naturally fit your project. Briefly explain their applications in your final design document.

### **3\. Testing and Evaluation**

Implement and execute the tests proposed in your previous design document.

*   Cover the major functionality and important error/edge cases.
    
*   Organize your tests under a `tests/` directory.
    
*   Provide a script or clear instructions to build and run the tests.
    
*   Execute the tests and record the actual results.
    

**Recommended Testing Framework:** [**GoogleTest**](https://github.com/google/googletest)

You are encouraged to use LLMs to help set up the GoogleTest environment, integrate it with CMake, and develop automated tests. You may use another appropriate testing approach. All tests should be repeatable and produce clear pass/fail results.

### **4\. Refine the Design Document**

Update the design document submitted in the previous milestone.

*   **Update the class design, interfaces, and diagrams if your implementation differs from the original design.**
    
*   Briefly explain any significant design changes.
    
*   Add an **Evaluation Results** section reporting your actual testing results.
    
*   Briefly discuss any failed tests or remaining limitations.
    

Example:

| Test | Expected Result | Actual Result | Status |
| --- | --- | --- | --- |
| Test 1 | Valid input accepted | Input accepted | Pass |
| Test 2 | Invalid input rejected | Error reported | Pass |

Your final document should accurately describe the **final implementation**, not just your original design plan.

**Submission**
--------------

Push your final implementation and updated design document to your GitHub repository.

Your repository should include:

*   Complete C++ source code.
    
*   Updated design document (`design.md` or `design.pdf`).
    
*   Test code under `tests/`.
    
*   `build.sh` and instructions for running the tests.
    

**Submit your Git repository link on Canvas.**

The project should build and run successfully following the provided instructions.

Grading — 25 Points
-------------------

| Category | Points |
| --- | --- |
| Implementation of the proposed system design | 10 |
| Appropriate use of C++ language features | 5 |
| Test implementation and execution | 5 |
| Updated design document and evaluation results | 5 |
| **Total** | **25** |

Optional Bonus — Design Pattern (+5 Points)
-------------------------------------------

If you proposed a design pattern in the previous milestone, you may earn up to **5 additional points** by correctly implementing and integrating it into your project.

**Note**:  You are encouraged to use LLMs to reduce engineering effort, especially for setting up the testing environment. However, **you are responsible for understanding your implementation, verifying the correctness of your tests, and explaining your design decisions**.