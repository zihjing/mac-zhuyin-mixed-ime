// Copyright (c) 2026 and onwards The McBopomofo Authors.
//
// Permission is hereby granted, free of charge, to any person
// obtaining a copy of this software and associated documentation
// files (the "Software"), to deal in the Software without
// restriction, including without limitation the rights to use,
// copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following
// conditions:
//
// The above copyright notice and this permission notice shall be
// included in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
// EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
// OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
// NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
// HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
// WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
// FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
// OTHER DEALINGS IN THE SOFTWARE.

import XCTest

@testable import McBopomofo

/// Tests for mixed input: Bopomofo and English typed without switching modes.
///
/// The rules that decide what is Bopomofo and what is English are tested in
/// Source/Engine/MixedInput. These tests are about what the key handler does
/// with those decisions: what shows in the composing buffer, and what gets
/// committed to the client.
class KeyHandlerMixedInputTests: XCTestCase {

    var handler = KeyHandler()
    var state: InputState = InputState.Empty()
    /// Everything that would have been inserted into the client so far.
    var committed = ""
    var errorCount = 0

    var savedMixedInputEnabled = true
    var savedKeyboardLayout: KeyboardLayout = .standard
    var savedChineseConversionEnabled = false
    var savedAssociatedPhrasesEnabled = false
    var savedHalfWidthPunctuationEnabled = false
    var savedChooseCandidateUsingSpace = true
    var savedEscToCleanInputBuffer = false
    var savedSwitchInputSourceUponShiftLetterKeyComboEnabled = false

    override func setUpWithError() throws {
        savedMixedInputEnabled = Preferences.mixedInputEnabled
        savedKeyboardLayout = Preferences.keyboardLayout
        savedChineseConversionEnabled = Preferences.chineseConversionEnabled
        savedAssociatedPhrasesEnabled = Preferences.associatedPhrasesEnabled
        savedHalfWidthPunctuationEnabled = Preferences.halfWidthPunctuationEnabled
        savedChooseCandidateUsingSpace = Preferences.chooseCandidateUsingSpace
        savedEscToCleanInputBuffer = Preferences.escToCleanInputBuffer
        savedSwitchInputSourceUponShiftLetterKeyComboEnabled =
            Preferences.switchInputSourceUponShiftLetterKeyComboEnabled

        Preferences.mixedInputEnabled = true
        Preferences.keyboardLayout = .standard
        Preferences.chineseConversionEnabled = false
        Preferences.associatedPhrasesEnabled = false
        Preferences.halfWidthPunctuationEnabled = false
        Preferences.chooseCandidateUsingSpace = true
        Preferences.escToCleanInputBuffer = false
        Preferences.switchInputSourceUponShiftLetterKeyComboEnabled = false

        LanguageModelManager.loadDataModels()
        handler = KeyHandler()
        handler.inputMode = .bopomofo
        // Mixed input is set up here, the same as when the input method is
        // activated.
        handler.syncWithPreferences()

        state = InputState.Empty()
        committed = ""
        errorCount = 0
    }

    override func tearDownWithError() throws {
        Preferences.mixedInputEnabled = savedMixedInputEnabled
        Preferences.keyboardLayout = savedKeyboardLayout
        Preferences.chineseConversionEnabled = savedChineseConversionEnabled
        Preferences.associatedPhrasesEnabled = savedAssociatedPhrasesEnabled
        Preferences.halfWidthPunctuationEnabled = savedHalfWidthPunctuationEnabled
        Preferences.chooseCandidateUsingSpace = savedChooseCandidateUsingSpace
        Preferences.escToCleanInputBuffer = savedEscToCleanInputBuffer
        Preferences.switchInputSourceUponShiftLetterKeyComboEnabled =
            savedSwitchInputSourceUponShiftLetterKeyComboEnabled
    }

    // MARK: - Helpers

    /// Does the bookkeeping that the input method controller does when the
    /// state changes, so that the tests can tell what the client receives.
    private func accept(_ newState: InputState) {
        if let committing = newState as? InputState.Committing {
            committed += committing.poppedText
        } else if newState is InputState.Empty, let previous = state as? InputState.NotEmpty {
            committed += previous.composingBuffer
        }
        state = newState
    }

    @discardableResult
    private func press(
        _ text: String, keyCode: UInt16 = 0, code: UInt16? = nil,
        flags: NSEvent.ModifierFlags = []
    ) -> Bool {
        let input = KeyHandlerInput(
            inputText: text, keyCode: keyCode, charCode: code ?? charCode(text), flags: flags,
            isVerticalMode: false)
        return handler.handle(input: input, state: state) { newState in
            self.accept(newState)
        } errorCallback: {
            self.errorCount += 1
        }
    }

    /// Types the keys one by one. Uppercase letters are typed with Shift.
    private func typeKeys(_ keys: String) {
        for key in keys {
            press(String(key), flags: key.isUppercase ? .shift : [])
        }
    }

    @discardableResult
    private func pressEnter() -> Bool {
        press("\r", keyCode: 36, code: 13)
    }

    @discardableResult
    private func pressBackspace() -> Bool {
        press("\u{8}", keyCode: 51, code: 8)
    }

    @discardableResult
    private func pressEsc() -> Bool {
        press("\u{1b}", keyCode: 53, code: 27)
    }

    private var composingBuffer: String? {
        (state as? InputState.NotEmpty)?.composingBuffer
    }

    // MARK: - Chinese

    func testChineseIsComposedAsUsual() {
        typeKeys("su3cl3")
        XCTAssertTrue(state is InputState.Inputting, "\(state)")
        XCTAssertEqual(composingBuffer, "你好")
        XCTAssertEqual(committed, "")
    }

    func testPendingKeysShowAsBopomofoWhileTheyCanBeASyllable() {
        typeKeys("s")
        XCTAssertEqual(composingBuffer, "ㄋ")
        typeKeys("u")
        XCTAssertEqual(composingBuffer, "ㄋㄧ")
        XCTAssertEqual(committed, "")
    }

    func testFirstToneWithSpace() {
        typeKeys("vu ")
        XCTAssertTrue(state is InputState.Inputting, "\(state)")
        XCTAssertEqual(composingBuffer?.count, 1)
        XCTAssertNotEqual(composingBuffer, "ㄒㄧ")
        XCTAssertEqual(committed, "")
    }

    func testSpaceAfterChineseStillOpensCandidates() {
        typeKeys("su3")
        typeKeys(" ")
        XCTAssertTrue(state is InputState.ChoosingCandidate, "\(state)")
    }

    func testChinesePunctuationStillWorks() {
        typeKeys("su3")
        press("<", flags: .shift)
        XCTAssertEqual(composingBuffer, "你，")
    }

    // MARK: - English

    func testPendingKeysShowAsLettersOnceTheyCannotBeASyllable() {
        typeKeys("he")
        XCTAssertEqual(composingBuffer, "he")
        typeKeys("llo")
        XCTAssertEqual(composingBuffer, "hello")
        XCTAssertEqual(committed, "")
    }

    func testEnglishWordGoesStraightToTheClient() {
        typeKeys("hello ")
        XCTAssertEqual(committed, "hello ")
        XCTAssertTrue(state is InputState.Empty, "\(state)")
    }

    func testEnglishSentence() {
        typeKeys("this is a test ")
        XCTAssertEqual(committed, "this is a test ")
        XCTAssertTrue(state is InputState.Empty, "\(state)")
    }

    func testUppercaseIsEnglish() {
        typeKeys("iPhone ")
        XCTAssertEqual(committed, "iPhone ")
        typeKeys("OK ")
        XCTAssertEqual(committed, "iPhone OK ")
    }

    func testWordsWithNumbersStayEnglish() {
        typeKeys("gpt4 ")
        XCTAssertEqual(committed, "gpt4 ")
        typeKeys("2024 ")
        XCTAssertEqual(committed, "gpt4 2024 ")
    }

    func testPunctuationInsideEnglish() {
        typeKeys("don't ")
        XCTAssertEqual(committed, "don't ")
        typeKeys("www.google.com ")
        XCTAssertEqual(committed, "don't www.google.com ")
    }

    func testAmbiguousKeysFollowThePreviousWord() {
        // "up" is also ㄧㄣ. After an English word it stays English.
        typeKeys("check up ")
        XCTAssertEqual(committed, "check up ")
        XCTAssertTrue(state is InputState.Empty, "\(state)")
    }

    func testAmbiguousKeysAreChineseWithoutContext() {
        typeKeys("up ")
        XCTAssertTrue(state is InputState.Inputting, "\(state)")
        XCTAssertEqual(composingBuffer?.count, 1)
        XCTAssertEqual(committed, "")
    }

    // MARK: - Chinese and English together

    func testEnglishAfterChineseJoinsTheComposingBuffer() {
        typeKeys("su3cl3hello")
        XCTAssertEqual(composingBuffer, "你好hello")
        typeKeys(" ")
        XCTAssertTrue(state is InputState.Inputting, "\(state)")
        XCTAssertEqual(composingBuffer, "你好hello ")
        XCTAssertEqual(committed, "")

        pressEnter()
        XCTAssertEqual(committed, "你好hello ")
        XCTAssertTrue(state is InputState.Empty, "\(state)")
    }

    func testChineseAfterEnglishInTheComposingBuffer() {
        typeKeys("su3ok cl3")
        XCTAssertEqual(composingBuffer, "你ok 好")
        XCTAssertEqual(committed, "")
    }

    func testEnglishDirectlyFollowedByChinese() {
        typeKeys("hellosu3")
        XCTAssertEqual(committed, "hello")
        XCTAssertTrue(state is InputState.Inputting, "\(state)")
        XCTAssertEqual(composingBuffer, "你")
    }

    func testEnglishDirectlyFollowedByChineseInTheComposingBuffer() {
        typeKeys("cl3hellosu3")
        XCTAssertEqual(composingBuffer, "好hello你")
        XCTAssertEqual(committed, "")
    }

    func testKnownWordFollowedByOneKeySyllable() {
        typeKeys("appu ")
        XCTAssertEqual(committed, "app")
        XCTAssertTrue(state is InputState.Inputting, "\(state)")
        XCTAssertEqual(composingBuffer?.count, 1)
    }

    // MARK: - Enter, Backspace, Esc and other keys

    func testEnterCommitsPendingKeysAsTyped() {
        typeKeys("vu")
        XCTAssertEqual(composingBuffer, "ㄒㄧ")
        XCTAssertTrue(pressEnter())
        XCTAssertEqual(committed, "vu")
        XCTAssertTrue(state is InputState.Empty, "\(state)")
    }

    func testEnterCommitsPendingKeysAfterChinese() {
        typeKeys("su3vu")
        XCTAssertEqual(composingBuffer, "你ㄒㄧ")
        XCTAssertTrue(pressEnter())
        XCTAssertEqual(committed, "你vu")
        XCTAssertTrue(state is InputState.Empty, "\(state)")
    }

    func testBackspaceRemovesPendingKeys() {
        typeKeys("hel")
        pressBackspace()
        XCTAssertEqual(composingBuffer, "he")
        pressBackspace()
        // One key left: it could be Bopomofo again.
        XCTAssertEqual(composingBuffer, "ㄘ")
        pressBackspace()
        XCTAssertTrue(state is InputState.EmptyIgnoringPreviousState, "\(state)")
        XCTAssertEqual(committed, "")
    }

    func testBackspaceGoesThroughEnglishOneCharacterAtATime() {
        typeKeys("su3cl3ok ")
        XCTAssertEqual(composingBuffer, "你好ok ")
        pressBackspace()
        XCTAssertEqual(composingBuffer, "你好ok")
        pressBackspace()
        XCTAssertEqual(composingBuffer, "你好o")
        pressBackspace()
        XCTAssertEqual(composingBuffer, "你好")
        pressBackspace()
        XCTAssertEqual(composingBuffer, "你")
    }

    func testEscDropsPendingKeysOnly() {
        typeKeys("su3hel")
        XCTAssertEqual(composingBuffer, "你hel")
        XCTAssertTrue(pressEsc())
        XCTAssertEqual(composingBuffer, "你")
        XCTAssertEqual(committed, "")
    }

    func testEscWithNothingElseLeavesNothing() {
        typeKeys("hel")
        XCTAssertTrue(pressEsc())
        XCTAssertTrue(state is InputState.EmptyIgnoringPreviousState, "\(state)")
        XCTAssertEqual(committed, "")
    }

    func testCursorKeyWaitsForPendingKeys() {
        typeKeys("su3he")
        let handled = press(" ", keyCode: KeyCode.left.rawValue, code: 0)
        XCTAssertTrue(handled)
        XCTAssertEqual(errorCount, 1)
        XCTAssertEqual(composingBuffer, "你he")
    }

    func testForceCommitKeepsPendingKeys() {
        typeKeys("su3he")
        handler.handleForceCommit { newState in
            self.accept(newState)
        }
        XCTAssertEqual(committed, "你he")
    }

    func testForceCommitWithOnlyPendingKeys() {
        typeKeys("he")
        handler.handleForceCommit { newState in
            self.accept(newState)
        }
        XCTAssertEqual(committed, "he")
    }

    // MARK: - Turning it off

    func testTurnedOffByPreference() {
        Preferences.mixedInputEnabled = false
        handler.syncWithPreferences()

        // Without mixed input every key is Bopomofo, as it has always been:
        // the second consonant replaces the first.
        typeKeys("he")
        XCTAssertEqual(composingBuffer, "ㄍ")
        XCTAssertEqual(committed, "")
    }

    func testNotAvailableWithLayoutsThatShareKeys() {
        Preferences.keyboardLayout = .hsu
        handler.syncWithPreferences()

        typeKeys("l")
        XCTAssertTrue(state is InputState.Inputting, "\(state)")
        XCTAssertNotEqual(composingBuffer, "l")
        XCTAssertEqual(committed, "")
    }

    func testNotUsedInPlainBopomofoMode() {
        handler.inputMode = .plainBopomofo
        typeKeys("he")
        XCTAssertEqual(composingBuffer, "ㄍ")
        XCTAssertEqual(committed, "")
    }
}
