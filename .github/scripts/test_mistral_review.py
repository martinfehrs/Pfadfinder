import io
import json
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
from urllib.error import HTTPError

import mistral_review as review

DIFF = """diff --git a/src/example.cpp b/src/example.cpp
index 1234567..89abcde 100644
--- a/src/example.cpp
+++ b/src/example.cpp
@@ -1,3 +1,4 @@
 context one
+added two
 context three
-removed four
+added four
"""


def make_config(api_key="mistral-key"):
    return review.Config(
        repository="owner/repository",
        github_token="github-token",
        mistral_api_key=api_key,
        event_path="event.json",
    )


def make_pull_request(head_repository="owner/repository"):
    return review.PullRequest(
        number=7,
        title="Beispiel",
        body="Beschreibung",
        head_sha="a" * 40,
        head_repository=head_repository,
    )


def make_finding():
    return review.Finding(
        severity="high",
        file="src/example.cpp",
        line=2,
        title="Fehlerhafte Berechnung",
        description="Die Berechnung verwendet einen falschen Wert.",
        suggestion="Korrigiere den Wert und ergänze einen Test.",
    )


def make_payload():
    return {
        "summary": "Ein blockierender Befund.",
        "findings": [
            {
                "severity": "high",
                "file": "src/example.cpp",
                "line": 2,
                "title": "Fehlerhafte Berechnung",
                "description": "Die Berechnung verwendet einen falschen Wert.",
                "suggestion": "Korrigiere den Wert und ergänze einen Test.",
            }
        ],
    }


class ChangedLinesTests(unittest.TestCase):
    def test_added_lines_are_mapped_to_new_file(self):
        self.assertEqual(
            review.changed_lines_by_file(DIFF),
            {"src/example.cpp": {2, 4}},
        )


class ValidationTests(unittest.TestCase):
    def setUp(self):
        self.changed = review.changed_lines_by_file(DIFF)

    def test_valid_review_is_accepted(self):
        result = review.validate_review(make_payload(), self.changed)
        self.assertEqual(result.summary, "Ein blockierender Befund.")
        self.assertEqual(result.findings, [make_finding()])

    def test_unknown_file_is_rejected(self):
        payload = make_payload()
        payload["findings"][0]["file"] = "src/other.cpp"
        with self.assertRaises(review.ReviewError):
            review.validate_review(payload, self.changed)

    def test_context_line_is_rejected(self):
        payload = make_payload()
        payload["findings"][0]["line"] = 1
        with self.assertRaises(review.ReviewError):
            review.validate_review(payload, self.changed)

    def test_unknown_severity_is_rejected(self):
        payload = make_payload()
        payload["findings"][0]["severity"] = "unknown"
        with self.assertRaises(review.ReviewError):
            review.validate_review(payload, self.changed)

    def test_non_string_severity_is_rejected(self):
        payload = make_payload()
        payload["findings"][0]["severity"] = ["high"]
        with self.assertRaises(review.ReviewError):
            review.validate_review(payload, self.changed)

    def test_file_level_finding_allows_line_zero(self):
        payload = make_payload()
        payload["findings"][0]["line"] = 0
        result = review.validate_review(payload, self.changed)
        self.assertEqual(result.findings[0].line, 0)


class FormatTests(unittest.TestCase):
    def test_findings_are_blocking_and_sanitized(self):
        finding = make_finding()
        finding = review.Finding(
            severity=finding.severity,
            file=finding.file,
            line=finding.line,
            title="<script> @admin",
            description=finding.description,
            suggestion=finding.suggestion,
        )
        body = review.format_review(review.Review("Zusammenfassung", [finding]), "a" * 40)
        self.assertIn(review.MARKER, body)
        self.assertIn("Blockierend", body)
        self.assertIn("&lt;script&gt;", body)
        self.assertIn("@\u200badmin", body)
        self.assertNotIn("<script>", body)

    def test_clean_review_is_not_blocking(self):
        body = review.format_review(review.Review("Sauber", []), "a" * 40)
        self.assertIn("Keine blockierenden Befunde", body)
        self.assertNotIn("Check schlägt fehl", body)


class RequestTests(unittest.TestCase):
    def test_structured_response_is_parsed(self):
        response = {
            "choices": [
                {
                    "finish_reason": "stop",
                    "message": {"content": json.dumps(make_payload())},
                }
            ]
        }
        with patch.object(review, "http_request", return_value=json.dumps(response)) as request:
            result = review.request_review(
                "key",
                make_pull_request(),
                DIFF,
                review.changed_lines_by_file(DIFF),
            )
        self.assertEqual(result.findings, [make_finding()])
        payload = request.call_args.kwargs["payload"]
        self.assertEqual(payload["model"], "mistral-large-latest")
        self.assertEqual(payload["response_format"]["type"], "json_schema")
        self.assertEqual(payload["temperature"], 0)

    def test_truncated_response_is_rejected(self):
        response = {
            "choices": [
                {
                    "finish_reason": "length",
                    "message": {"content": "{}"},
                }
            ]
        }
        with patch.object(review, "http_request", return_value=json.dumps(response)):
            with self.assertRaises(review.ReviewError):
                review.request_review(
                    "key",
                    make_pull_request(),
                    DIFF,
                    review.changed_lines_by_file(DIFF),
                )

    def test_oversized_diff_is_rejected(self):
        with patch.object(
            review,
            "github_request",
            return_value="x" * (review.MAX_DIFF_CHARS + 1),
        ):
            with self.assertRaises(review.ReviewError):
                review.get_diff(make_config(), make_pull_request())

    def test_http_error_does_not_expose_response_body_or_token(self):
        error = HTTPError(
            "https://api.mistral.ai/v1/chat/completions",
            401,
            "Unauthorized",
            {},
            io.BytesIO(b"secret-response-token"),
        )
        with patch.object(review, "urlopen", side_effect=error):
            with self.assertRaises(review.ReviewError) as caught:
                review.http_request(
                    "https://api.mistral.ai/v1/chat/completions",
                    "secret-request-token",
                    method="POST",
                    payload={},
                )
        self.assertNotIn("secret-response-token", str(caught.exception))
        self.assertNotIn("secret-request-token", str(caught.exception))


class CommentTests(unittest.TestCase):
    def test_existing_bot_comment_is_updated(self):
        comments = [
            {
                "id": 42,
                "body": f"{review.MARKER}\nalt",
                "user": {"login": review.BOT_LOGIN},
            }
        ]
        with (
            patch.object(review, "github_json", return_value=comments),
            patch.object(review, "github_request") as request,
        ):
            review.upsert_comment(make_config(), 7, "neu")
        request.assert_called_once_with(
            make_config(),
            "/issues/comments/42",
            method="PATCH",
            payload={"body": "neu"},
        )

    def test_marker_from_another_user_does_not_trigger_update(self):
        comments = [
            {
                "id": 42,
                "body": review.MARKER,
                "user": {"login": "another-user"},
            }
        ]
        with (
            patch.object(review, "github_json", return_value=comments),
            patch.object(review, "github_request") as request,
        ):
            review.upsert_comment(make_config(), 7, "neu")
        request.assert_called_once_with(
            make_config(),
            "/issues/7/comments",
            method="POST",
            payload={"body": "neu"},
        )


class MainTests(unittest.TestCase):
    def invoke_main(self, config, pull_request, result=None, error=None):
        with (
            patch.object(review.Config, "from_environment", return_value=config),
            patch.object(review, "load_pull_request", return_value=pull_request),
            patch.object(review, "get_diff", return_value=DIFF) as get_diff,
            patch.object(review, "request_review") as request_review,
            patch.object(review, "upsert_comment") as upsert_comment,
        ):
            if error is not None:
                request_review.side_effect = error
            else:
                request_review.return_value = result
            code = review.main()
        return code, get_diff, request_review, upsert_comment

    def test_findings_return_two(self):
        result = review.Review("Befund", [make_finding()])
        code, _, _, upsert = self.invoke_main(make_config(), make_pull_request(), result=result)
        self.assertEqual(code, 2)
        self.assertIn("Blockierend", upsert.call_args.args[2])

    def test_clean_review_returns_zero(self):
        result = review.Review("Sauber", [])
        code, _, _, upsert = self.invoke_main(make_config(), make_pull_request(), result=result)
        self.assertEqual(code, 0)
        self.assertIn("Keine blockierenden Befunde", upsert.call_args.args[2])

    def test_api_error_returns_one_and_posts_error(self):
        code, _, _, upsert = self.invoke_main(
            make_config(),
            make_pull_request(),
            error=review.ReviewError("API nicht erreichbar"),
        )
        self.assertEqual(code, 1)
        self.assertIn("Review nicht ausführbar", upsert.call_args.args[2])
        self.assertIn("API nicht erreichbar", upsert.call_args.args[2])

    def test_missing_key_stops_before_diff_and_mistral_call(self):
        code, get_diff, request_review, upsert = self.invoke_main(
            make_config(api_key=""),
            make_pull_request(),
        )
        self.assertEqual(code, 1)
        get_diff.assert_not_called()
        request_review.assert_not_called()
        self.assertIn("MISTRAL_API_KEY", upsert.call_args.args[2])

    def test_fork_is_rejected_before_diff(self):
        code, get_diff, request_review, upsert = self.invoke_main(
            make_config(),
            make_pull_request(head_repository="fork/repository"),
        )
        self.assertEqual(code, 1)
        get_diff.assert_not_called()
        request_review.assert_not_called()
        self.assertIn("Fork", upsert.call_args.args[2])


class EventTests(unittest.TestCase):
    def test_pull_request_is_loaded_from_event(self):
        event = {
            "pull_request": {
                "number": 7,
                "title": "Titel",
                "body": None,
                "head": {
                    "sha": "a" * 40,
                    "repo": {"full_name": "owner/repository"},
                },
            }
        }
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "event.json"
            path.write_text(json.dumps(event), encoding="utf-8")
            pull_request = review.load_pull_request(path)
        expected = review.PullRequest(7, "Titel", "", "a" * 40, "owner/repository")
        self.assertEqual(pull_request, expected)

    def test_non_object_event_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "event.json"
            path.write_text("[]", encoding="utf-8")
            with self.assertRaises(review.ReviewError):
                review.load_pull_request(path)


if __name__ == "__main__":
    unittest.main()
